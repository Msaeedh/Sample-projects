#include "telemetry.hpp"

#include <QApplication>
#include <QColor>
#include <QComboBox>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QLinearGradient>
#include <QMessageBox>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QSaveFile>
#include <QSerialPort>
#include <QSerialPortInfo>
#include <QTextStream>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>

#include <deque>
#include <string_view>

namespace {
constexpr std::size_t kMaxSamples = 120;

QString number(double value, int decimals) {
    return QString::number(value, 'f', decimals);
}

class Plot final : public QWidget {
public:
    explicit Plot(const std::deque<telemetry::Sample>& samples) : samples_(samples) {
        setMinimumHeight(285);
        setAccessibleName("Last 120 samples, plotted as temperature and signal");
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        const QRectF box = rect().adjusted(1, 1, -1, -1);
        QLinearGradient backdrop(box.topLeft(), box.bottomRight());
        backdrop.setColorAt(0, QColor("#172732"));
        backdrop.setColorAt(1, QColor("#112029"));
        painter.setBrush(backdrop);
        painter.setPen(QPen(QColor("#395361")));
        painter.drawRoundedRect(box, 12, 12);

        const QRectF area = box.adjusted(52, 43, -52, -38);
        if (area.width() <= 0 || area.height() <= 0) return;
        const QColor tempColor("#8ce5b5");
        const QColor voltageColor("#8dc6ff");
        painter.setPen(tempColor);
        painter.drawText(QRectF(area.left(), 12, area.width() / 2, 20), Qt::AlignLeft, "TEMPERATURE (°C)");
        painter.setPen(voltageColor);
        painter.drawText(QRectF(area.center().x(), 12, area.width() / 2, 20), Qt::AlignRight, "SIGNAL (mV)");

        // Use the entire validated protocol range, with independent axes for the two units.
        for (int level = 0; level <= 4; ++level) {
            const double fraction = level / 4.0;
            const double y = area.bottom() - fraction * area.height();
            painter.setPen(QPen(QColor("#395361"), 1, Qt::DashLine));
            painter.drawLine(QPointF(area.left(), y), QPointF(area.right(), y));
            painter.setPen(tempColor);
            painter.drawText(QRectF(1, y - 10, 44, 20), Qt::AlignRight | Qt::AlignVCenter,
                             number(-40 + fraction * 165, 1));
            painter.setPen(voltageColor);
            painter.drawText(QRectF(area.right() + 8, y - 10, 42, 20), Qt::AlignLeft | Qt::AlignVCenter,
                             number(fraction * 5000, 0));
        }
        painter.setPen(QColor("#b7c8d0"));
        painter.drawText(QRectF(area.left(), area.bottom() + 9, area.width(), 20),
                         Qt::AlignCenter, "Sample order · newest at right");
        if (samples_.empty()) {
            painter.drawText(area, Qt::AlignCenter, "Waiting for telemetry");
            return;
        }

        const auto drawTrace = [&](bool temperature, QColor color) {
            QPainterPath path;
            QPointF point;
            for (std::size_t i = 0; i < samples_.size(); ++i) {
                const auto& sample = samples_[i];
                const double position = temperature ? (sample.temperatureCentiC + 4000) / 16500.0
                                                    : sample.signalMv / 5000.0;
                const double slot = (kMaxSamples - samples_.size() + i) / double(kMaxSamples - 1);
                point = {area.left() + slot * area.width(), area.bottom() - position * area.height()};
                if (i == 0) path.moveTo(point);
                else path.lineTo(point);
            }
            painter.setPen(QPen(color, 2));
            painter.setBrush(Qt::NoBrush);
            painter.drawPath(path);
            painter.setBrush(color);
            painter.drawEllipse(point, 3, 3);
            painter.setBrush(Qt::NoBrush);
        };
        drawTrace(true, tempColor);
        drawTrace(false, voltageColor);
    }

private:
    const std::deque<telemetry::Sample>& samples_;
};

class Dashboard final : public QWidget {
public:
    Dashboard() {
        setWindowTitle("Telemetry Dashboard");
        resize(820, 540);
        setMinimumWidth(600);
        setStyleSheet(R"(
            QWidget { background: #101d25; color: #e8f4f9; font-size: 15px; }
            QLabel#heading { font-size: 27px; font-weight: bold; }
            QLabel#status { color: #b7c8d0; }
            QLabel#metrics { color: #8ce5b5; font-size: 19px; font-weight: bold; }
            QPushButton, QComboBox { padding: 8px; border: 1px solid #58707d; border-radius: 6px; background: #20333e; }
            QPushButton:disabled, QComboBox:disabled { color: #a4b3b9; border-color: #3a4b53; }
            QPushButton:focus, QComboBox:focus { border-color: #8ce5b5; }
        )");

        auto* layout = new QVBoxLayout(this);
        layout->setContentsMargins(24, 20, 24, 20);
        layout->setSpacing(13);
        auto* heading = new QLabel("Telemetry Dashboard");
        heading->setObjectName("heading");
        layout->addWidget(heading);

        auto* controls = new QHBoxLayout;
        mode_ = new QComboBox;
        mode_->addItems({"Simulator", "Serial · 115200 baud"});
        mode_->setAccessibleName("Telemetry source");
        ports_ = new QComboBox;
        ports_->setAccessibleName("Serial port");
        auto* refresh = new QPushButton("Refresh");
        refresh->setAccessibleName("Refresh available serial ports");
        action_ = new QPushButton("Start");
        export_ = new QPushButton("Export CSV");
        export_->setEnabled(false);
        for (QWidget* control : {static_cast<QWidget*>(mode_), static_cast<QWidget*>(ports_),
                                 static_cast<QWidget*>(refresh), static_cast<QWidget*>(action_),
                                 static_cast<QWidget*>(export_)}) controls->addWidget(control);
        layout->addLayout(controls);

        metrics_ = new QLabel;
        metrics_->setObjectName("metrics");
        plot_ = new Plot(samples_);
        status_ = new QLabel("Choose a source and select Start.");
        status_->setObjectName("status");
        status_->setWordWrap(true);
        layout->addWidget(metrics_);
        layout->addWidget(plot_, 1);
        layout->addWidget(status_);
        refreshPorts();
        QObject::connect(refresh, &QPushButton::clicked, this, [this] { refreshPorts(); });
        QObject::connect(mode_, &QComboBox::currentIndexChanged, this, [this] { updateControls(); });
        QObject::connect(action_, &QPushButton::clicked, this, [this] { isRunning() ? stop() : start(); });
        QObject::connect(export_, &QPushButton::clicked, this, [this] { exportCsv(); });
        QObject::connect(&serial_, &QSerialPort::readyRead, this, [this] {
            while (serial_.isOpen() && serial_.bytesAvailable() > 0) {
                const QByteArray bytes = serial_.read(4096);
                if (bytes.isEmpty()) break;
                consume({bytes.constData(), static_cast<std::size_t>(bytes.size())});
            }
        });
        QObject::connect(&serial_, &QSerialPort::errorOccurred, this, [this](QSerialPort::SerialPortError error) {
            if (error == QSerialPort::ResourceError && serial_.isOpen()) {
                const QString detail = serial_.errorString();
                stop();
                status_->setText("Serial connection lost: " + detail);
            }
        });
        QObject::connect(&timer_, &QTimer::timeout, this, [this] {
            consume(telemetry::encode(telemetry::simulatedSample(sequence_++)));
        });
        updateControls();
        updateData();
    }

    void start() {
        if (isRunning()) return;
        if (mode_->currentIndex() == 1) {
            if (ports_->currentIndex() < 0) {
                status_->setText("No serial port selected. Connect a device and select Refresh.");
                return;
            }
            serial_.setPortName(ports_->currentText());
            serial_.setBaudRate(115200);
            serial_.setReadBufferSize(8192);
            if (!serial_.open(QIODevice::ReadOnly)) {
                status_->setText("Could not open serial port: " + serial_.errorString());
                return;
            }
            status_->setText("Listening on " + ports_->currentText() + " · 115200 / 8N1");
        } else {
            timer_.start(200);
            status_->setText("Simulator running · one sample every 200 ms");
        }
        sequence_ = 0;
        decoder_ = telemetry::FrameDecoder{};
        samples_.clear();
        updateData();
        updateControls();
    }

    std::size_t sampleCount() const { return samples_.size(); }

private:
    bool isRunning() const { return timer_.isActive() || serial_.isOpen(); }

    void stop() {
        timer_.stop();
        if (serial_.isOpen()) serial_.close();
        status_->setText("Stopped. The current sample window remains available for export.");
        updateControls();
    }

    void refreshPorts() {
        if (isRunning()) return;
        const QString previous = ports_->currentText();
        ports_->clear();
        for (const auto& port : QSerialPortInfo::availablePorts()) ports_->addItem(port.portName());
        const int index = ports_->findText(previous);
        if (index >= 0) ports_->setCurrentIndex(index);
        updateControls();
    }

    void updateControls() {
        const bool running = isRunning();
        mode_->setEnabled(!running);
        ports_->setEnabled(!running && mode_->currentIndex() == 1);
        action_->setText(running ? "Stop" : "Start");
    }

    void consume(std::string_view bytes) {
        for (auto sample : decoder_.feed(bytes)) {
            if (samples_.size() == kMaxSamples) samples_.pop_front();
            samples_.push_back(sample);
        }
        updateData();
    }

    void updateData() {
        QString summary("Waiting for data");
        if (!samples_.empty()) {
            const auto& last = samples_.back();
            summary = QString("%1 °C   /   %2 mV   /   Sequence %3")
                          .arg(number(last.temperatureCentiC / 100.0, 2))
                          .arg(last.signalMv).arg(last.sequence);
        }
        summary += QString("   /   Rejected: %1").arg(static_cast<qulonglong>(decoder_.rejected()));
        metrics_->setText(summary);
        export_->setEnabled(!samples_.empty());
        plot_->update();
    }

    void exportCsv() {
        const QString path = QFileDialog::getSaveFileName(this, "Export sample window",
                                                           "telemetry.csv", "CSV files (*.csv)");
        if (path.isEmpty()) return;
        QSaveFile file(path);
        if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            QTextStream output(&file);
            output << "sequence,temperature_c,signal_mv\n";
            for (const auto& sample : samples_)
                output << sample.sequence << ',' << number(sample.temperatureCentiC / 100.0, 2)
                       << ',' << sample.signalMv << '\n';
            output.flush();
            if (output.status() == QTextStream::Ok && file.commit()) {
                status_->setText("Sample window exported.");
                return;
            }
        }
        QMessageBox::warning(this, "Export failed", file.errorString());
    }

    QTimer timer_;
    QSerialPort serial_;
    std::deque<telemetry::Sample> samples_;
    telemetry::FrameDecoder decoder_;
    std::uint32_t sequence_ = 0;
    QComboBox* mode_ = nullptr;
    QComboBox* ports_ = nullptr;
    QPushButton* action_ = nullptr;
    QPushButton* export_ = nullptr;
    QLabel* metrics_ = nullptr;
    QLabel* status_ = nullptr;
    Plot* plot_ = nullptr;
};
}

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    Dashboard dashboard;
    dashboard.show();
    if (app.arguments().contains("--smoke")) {
        dashboard.start();
        QTimer smoke;
        smoke.setInterval(50);
        QObject::connect(&smoke, &QTimer::timeout, &app, [&] {
            if (dashboard.sampleCount() >= 2) app.exit(0);
        });
        smoke.start();
        QTimer::singleShot(3000, &app, [&] { app.exit(1); });
        return app.exec();
    }
    return app.exec();
}
