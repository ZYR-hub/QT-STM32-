#include "controlpanel.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QLabel>
#include <QPushButton>
#include <QTextEdit>
#include <QComboBox>
#include <QGroupBox>
#include <QMessageBox>
#include <QSerialPortInfo>
#include <QDateTime>
#include <QDebug>
#include <QTextCursor>
#include <QCloseEvent>   // 添加这行
#include <QThread>       // 添加这行
#include <QApplication>  // 添加这行

ControlPanel::ControlPanel(const QString &username, QWidget *parent)
    : QDialog(parent), currentUsername(username), currentTemperature(0.0),
      currentHumidity(0.0), currentLockState(0), isConnected(false)
{
    // 设置窗口标志，防止最小化等问题
    this->setWindowFlags(Qt::Dialog | Qt::WindowTitleHint |
                        Qt::WindowSystemMenuHint | Qt::WindowCloseButtonHint |
                        Qt::WindowMinimizeButtonHint | Qt::WindowMaximizeButtonHint);

    this->setWindowTitle("Smart Control Panel - " + username);
    this->resize(900, 700);

    // 设置模态，确保用户必须操作
    this->setModal(false); // 非模态，但保持在最前

    // 默认串口设置
    serialPortName = "COM8";
    baudRate = 115200;

    // 安装事件过滤器
    this->installEventFilter(this);

    // 初始化UI
    setupUI();

    // 初始化串口
    initSerialPort();

    // 创建定时器更新显示
    updateTimer = new QTimer(this);
    connect(updateTimer, &QTimer::timeout, this, &ControlPanel::updateSensorDisplay);
    updateTimer->start(1000);  // 每秒更新

    qDebug() << "ControlPanel created for user:" << username;
}

// 重写 closeEvent 确保正确关闭
void ControlPanel::closeEvent(QCloseEvent *event)
{
    qDebug() << "ControlPanel::closeEvent - Closing control panel";

    // 调用 onBackClicked 确保正确清理
    onBackClicked();

    // 接受关闭事件
    event->accept();
}

bool ControlPanel::eventFilter(QObject *obj, QEvent *event)
{
    if (obj == this && event->type() == QEvent::Close) {
        qDebug() << "ControlPanel close event intercepted";
        onBackClicked(); // 确保通过正常流程关闭
        return true; // 阻止默认关闭
    }
    return QDialog::eventFilter(obj, event);
}

ControlPanel::~ControlPanel()
{
    if (serialPort && serialPort->isOpen()) {
        serialPort->close();
    }
    delete serialPort;

    if (updateTimer && updateTimer->isActive()) {
        updateTimer->stop();
    }
    delete updateTimer;
}

void ControlPanel::setupUI()
{
    // Create main layout
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(15);
    mainLayout->setContentsMargins(20, 20, 20, 20);

    // Title area
    QHBoxLayout *titleLayout = new QHBoxLayout();
    titleLabel = new QLabel("Smart Home Control System", this);
    QFont titleFont("Arial", 20, QFont::Bold);
    titleLabel->setFont(titleFont);
    titleLabel->setStyleSheet("color: #2c3e50;");

    userLabel = new QLabel("User: " + currentUsername, this);
    userLabel->setFont(QFont("Arial", 12));
    userLabel->setStyleSheet("color: #7f8c8d;");

    titleLayout->addWidget(titleLabel);
    titleLayout->addStretch();
    titleLayout->addWidget(userLabel);
    mainLayout->addLayout(titleLayout);

    // Serial port control area
    QGroupBox *serialGroup = new QGroupBox("Serial Port Settings", this);
    QGridLayout *serialLayout = new QGridLayout();

    QLabel *portLabel = new QLabel("Port:");
    portComboBox = new QComboBox();

    // Get available ports
    QList<QSerialPortInfo> ports = QSerialPortInfo::availablePorts();
    for (const QSerialPortInfo &port : ports) {
        portComboBox->addItem(port.portName());
    }

    QLabel *baudLabel = new QLabel("Baud Rate:");
    baudComboBox = new QComboBox();
    baudComboBox->addItems(QStringList() << "9600" << "19200" << "38400" << "57600" << "115200");
    baudComboBox->setCurrentText("115200");

    connectBtn = new QPushButton("Connect", this);
    disconnectBtn = new QPushButton("Disconnect", this);
    disconnectBtn->setEnabled(false);

    serialLayout->addWidget(portLabel, 0, 0);
    serialLayout->addWidget(portComboBox, 0, 1);
    serialLayout->addWidget(baudLabel, 0, 2);
    serialLayout->addWidget(baudComboBox, 0, 3);
    serialLayout->addWidget(connectBtn, 0, 4);
    serialLayout->addWidget(disconnectBtn, 0, 5);

    connect(connectBtn, &QPushButton::clicked, [this]() {
        serialPortName = portComboBox->currentText();
        baudRate = baudComboBox->currentText().toInt();
        connectToSerialPort(serialPortName, baudRate);
    });

    connect(disconnectBtn, &QPushButton::clicked, [this]() {
        if (serialPort && serialPort->isOpen()) {
            serialPort->close();
            statusLabel->setText("Serial port disconnected");
            statusLabel->setStyleSheet("color: #e74c3c;");
            connectBtn->setEnabled(true);
            disconnectBtn->setEnabled(false);
            isConnected = false;
        }
    });

    serialGroup->setLayout(serialLayout);
    mainLayout->addWidget(serialGroup);

    // Sensor data display area
    QGroupBox *sensorGroup = new QGroupBox("Sensor Data", this);
    QGridLayout *sensorLayout = new QGridLayout();

    // Temperature display
    QLabel *tempTitle = new QLabel("Temperature:", this);
    tempTitle->setFont(QFont("Arial", 14, QFont::Bold));
    tempLabel = new QLabel("-- C", this);
    tempLabel->setFont(QFont("Arial", 24, QFont::Bold));
    tempLabel->setStyleSheet("color: #e74c3c; background-color: #fdf2e9; padding: 15px; border-radius: 10px;");
    tempLabel->setAlignment(Qt::AlignCenter);

    // Humidity display
    QLabel *humiTitle = new QLabel("Humidity:", this);
    humiTitle->setFont(QFont("Arial", 14, QFont::Bold));
    humiLabel = new QLabel("-- %", this);
    humiLabel->setFont(QFont("Arial", 24, QFont::Bold));
    humiLabel->setStyleSheet("color: #3498db; background-color: #ebf5fb; padding: 15px; border-radius: 10px;");
    humiLabel->setAlignment(Qt::AlignCenter);

    // Door lock status display
    QLabel *lockTitle = new QLabel("Door Lock Status:", this);
    lockTitle->setFont(QFont("Arial", 14, QFont::Bold));
    lockStateLabel = new QLabel("Unknown", this);
    lockStateLabel->setFont(QFont("Arial", 24, QFont::Bold));
    lockStateLabel->setStyleSheet("color: #2ecc71; background-color: #e8f8f5; padding: 15px; border-radius: 10px;");
    lockStateLabel->setAlignment(Qt::AlignCenter);

    sensorLayout->addWidget(tempTitle, 0, 0);
    sensorLayout->addWidget(tempLabel, 1, 0);
    sensorLayout->addWidget(humiTitle, 0, 1);
    sensorLayout->addWidget(humiLabel, 1, 1);
    sensorLayout->addWidget(lockTitle, 0, 2);
    sensorLayout->addWidget(lockStateLabel, 1, 2);

    sensorGroup->setLayout(sensorLayout);
    mainLayout->addWidget(sensorGroup);

    // Door lock control area
    QGroupBox *controlGroup = new QGroupBox("Door Lock Control", this);
    QHBoxLayout *controlLayout = new QHBoxLayout();

    lockBtn = new QPushButton("Lock Door", this);
    lockBtn->setFont(QFont("Arial", 12, QFont::Bold));
    lockBtn->setMinimumSize(120, 50);
    lockBtn->setStyleSheet(
        "QPushButton {"
        "    background-color: #e74c3c;"
        "    color: white;"
        "    border-radius: 8px;"
        "    font-size: 14px;"
        "}"
        "QPushButton:hover {"
        "    background-color: #c0392b;"
        "}"
        "QPushButton:disabled {"
        "    background-color: #bdc3c7;"
        "}"
    );
    lockBtn->setEnabled(false);

    unlockBtn = new QPushButton("Unlock Door", this);
    unlockBtn->setFont(QFont("Arial", 12, QFont::Bold));
    unlockBtn->setMinimumSize(120, 50);
    unlockBtn->setStyleSheet(
        "QPushButton {"
        "    background-color: #2ecc71;"
        "    color: white;"
        "    border-radius: 8px;"
        "    font-size: 14px;"
        "}"
        "QPushButton:hover {"
        "    background-color: #27ae60;"
        "}"
        "QPushButton:disabled {"
        "    background-color: #bdc3c7;"
        "}"
    );
    unlockBtn->setEnabled(false);

    controlLayout->addStretch();
    controlLayout->addWidget(lockBtn);
    controlLayout->addSpacing(20);
    controlLayout->addWidget(unlockBtn);
    controlLayout->addStretch();

    controlGroup->setLayout(controlLayout);
    mainLayout->addWidget(controlGroup);

    // Connect control button signals
    connect(lockBtn, &QPushButton::clicked, this, &ControlPanel::onLockDoor);
    connect(unlockBtn, &QPushButton::clicked, this, &ControlPanel::onUnlockDoor);

    // Log area
    QGroupBox *logGroup = new QGroupBox("System Log", this);
    QVBoxLayout *logLayout = new QVBoxLayout();

    logTextEdit = new QTextEdit(this);
    logTextEdit->setReadOnly(true);
    logTextEdit->setMaximumHeight(150);
    logTextEdit->setStyleSheet("background-color: #2c3e50; color: #ecf0f1; font-family: Consolas;");

    logLayout->addWidget(logTextEdit);
    logGroup->setLayout(logLayout);
    mainLayout->addWidget(logGroup);

    // Status bar
    QHBoxLayout *statusLayout = new QHBoxLayout();
    statusLabel = new QLabel("Waiting for serial port connection...", this);
    statusLabel->setStyleSheet("color: #7f8c8d; font-size: 12px;");

    backBtn = new QPushButton("Back to Main", this);
    backBtn->setMinimumSize(100, 35);
    backBtn->setStyleSheet(
        "QPushButton {"
        "    background-color: #95a5a6;"
        "    color: white;"
        "    border-radius: 5px;"
        "}"
        "QPushButton:hover {"
        "    background-color: #7f8c8d;"
        "}"
    );

    statusLayout->addWidget(statusLabel);
    statusLayout->addStretch();
    statusLayout->addWidget(backBtn);
    mainLayout->addLayout(statusLayout);

    // Connect back button
    connect(backBtn, &QPushButton::clicked, this, &ControlPanel::onBackClicked);
}



void ControlPanel::initSerialPort()
{
    serialPort = new QSerialPort(this);
    connect(serialPort, &QSerialPort::readyRead, this, &ControlPanel::readSerialData);
    connect(serialPort, static_cast<void(QSerialPort::*)(QSerialPort::SerialPortError)>(&QSerialPort::error),
            this, &ControlPanel::handleSerialError);
}

void ControlPanel::connectToSerialPort(const QString &portName, int baud)
{
    if (serialPort->isOpen()) {
        serialPort->close();
    }

    serialPort->setPortName(portName);
    serialPort->setBaudRate(baud);
    serialPort->setDataBits(QSerialPort::Data8);
    serialPort->setStopBits(QSerialPort::OneStop);
    serialPort->setParity(QSerialPort::NoParity);
    serialPort->setFlowControl(QSerialPort::NoFlowControl);

    if (serialPort->open(QIODevice::ReadWrite)) {
        statusLabel->setText(QString("Connected to %1, baud rate %2").arg(portName).arg(baud));
        statusLabel->setStyleSheet("color: #2ecc71;");

        connectBtn->setEnabled(false);
        disconnectBtn->setEnabled(true);
        lockBtn->setEnabled(true);
        unlockBtn->setEnabled(true);
        isConnected = true;

        logTextEdit->append(QString("[%1] Serial connection successful: %2 %3 bps")
                           .arg(QDateTime::currentDateTime().toString("hh:mm:ss"))
                           .arg(portName)
                           .arg(baud));
    } else {
        QMessageBox::critical(this, "Connection Failed",
            QString("Cannot connect to serial port %1\nError: %2").arg(portName).arg(serialPort->errorString()));
        statusLabel->setText("Connection failed");
        statusLabel->setStyleSheet("color: #e74c3c;");
    }
}

void ControlPanel::readSerialData()
{
    if (!serialPort || !serialPort->isOpen()) return;

    QByteArray newData = serialPort->readAll();

    if (!newData.isEmpty()) {
        dataBuffer.append(newData);

        // 记录原始数据用于调试
        QString hexString = newData.toHex().toUpper();
        qDebug() << "Received raw data (hex):" << hexString;

        // 查找完整的数据帧
       while (static_cast<int>(dataBuffer.size()) >= static_cast<int>(sizeof(SensorData))) {
            // 尝试解析数据帧
            SensorData sensorData;
            memcpy(&sensorData, dataBuffer.constData(), sizeof(SensorData));

            // 检查数据是否有效
            if (isValidSensorData(sensorData)) {
                parseSensorData(QByteArray((char*)&sensorData, sizeof(SensorData)));
                dataBuffer.remove(0, sizeof(SensorData));
            } else {
                // 数据无效，丢弃一个字节，重新尝试
                qDebug() << "Invalid data frame, discarding first byte";
                dataBuffer.remove(0, 1);
            }
        }

        // 显示原始数据到日志
        QString spacedHex;
        for (int i = 0; i < hexString.length(); i += 2) {
            if (!spacedHex.isEmpty()) spacedHex.append(' ');
            spacedHex.append(hexString.mid(i, 2));
        }

        logTextEdit->append(QString("[%1] Received: %2 bytes")
                           .arg(QDateTime::currentDateTime().toString("hh:mm:ss"))
                           .arg(newData.size()));

        // 自动滚动到底部
        QTextCursor cursor = logTextEdit->textCursor();
        cursor.movePosition(QTextCursor::End);
        logTextEdit->setTextCursor(cursor);
    }
}

// 添加数据有效性检查函数
bool ControlPanel::isValidSensorData(const SensorData &data)
{
    // 检查数据类型
    if (data.type > 2) return false;

    // 根据类型检查数据范围
    switch (data.type) {
    case 0:  // Temperature
        return (data.data.temp >= -20.0 && data.data.temp <= 60.0);
    case 1:  // Door lock status
        return (data.data.lock_state == 0 || data.data.lock_state == 1);
    case 2:  // Humidity
        return (data.data.humi >= 0.0 && data.data.humi <= 100.0);
    default:
        return false;
    }
}
void ControlPanel::parseSensorData(const QByteArray &data)
{
    if (static_cast<int>(data.size()) < static_cast<int>(sizeof(SensorData))) {
        qDebug() << "Data size too small:" << data.size();
        return;
    }

    SensorData sensorData;
    memcpy(&sensorData, data.constData(), sizeof(SensorData));

    // 验证数据类型
    if (sensorData.type > 2) {
        qDebug() << "Invalid data type:" << sensorData.type;
        return;
    }

    switch (sensorData.type) {
    case 0:  // Temperature
        // 验证温度值是否合理（-20°C 到 60°C）
        if (sensorData.data.temp >= -20.0 && sensorData.data.temp <= 60.0) {
            currentTemperature = sensorData.data.temp;
            qDebug() << "Temperature updated:" << currentTemperature;
        } else {
            qDebug() << "Invalid temperature:" << sensorData.data.temp;
        }
        break;
    case 1:  // Door lock status
        if (sensorData.data.lock_state == 0 || sensorData.data.lock_state == 1) {
            currentLockState = sensorData.data.lock_state;
            qDebug() << "Lock state updated:" << currentLockState;
        } else {
            qDebug() << "Invalid lock state:" << sensorData.data.lock_state;
        }
        break;
    case 2:  // Humidity
        // 验证湿度值是否合理（0% 到 100%）
        if (sensorData.data.humi >= 0.0 && sensorData.data.humi <= 100.0) {
            currentHumidity = sensorData.data.humi;
            qDebug() << "Humidity updated:" << currentHumidity;
        } else {
            qDebug() << "Invalid humidity:" << sensorData.data.humi;
        }
        break;
    default:
        qDebug() << "Unknown data type:" << sensorData.type;
        break;
    }
}
void ControlPanel::updateSensorDisplay()
{
    // 更新温度显示
    if (currentTemperature > -100.0 && currentTemperature < 100.0) {
        tempLabel->setText(QString("%1 C").arg(currentTemperature, 0, 'f', 1));
    } else {
        tempLabel->setText("-- C");
    }

    // 更新湿度显示
    if (currentHumidity >= 0.0 && currentHumidity <= 100.0) {
        humiLabel->setText(QString("%1 %").arg(currentHumidity, 0, 'f', 1));
    } else {
        humiLabel->setText("-- %");
    }

    // 更新门锁状态显示
    if (currentLockState == 0) {
        lockStateLabel->setText("Locked");
        lockStateLabel->setStyleSheet("color: #e74c3c; background-color: #fdf2e9; padding: 15px; border-radius: 10px;");
    } else if (currentLockState == 1) {
       lockStateLabel->setText("Unlocked");
        lockStateLabel->setStyleSheet("color: #2ecc71; background-color: #e8f8f5; padding: 15px; border-radius: 10px;");
    } else {
        lockStateLabel->setText("Unknown");
        lockStateLabel->setStyleSheet("color: #f39c12; background-color: #fef9e7; padding: 15px; border-radius: 10px;");
    }
}

void ControlPanel::sendCommand(const QByteArray &command)
{
    if (!serialPort || !serialPort->isOpen()) {
       QMessageBox::warning(this, "Warning", "Please connect to serial port first!");
        return;
    }

    // 发送前清空接收缓冲区，避免旧数据干扰
    serialPort->clear(QSerialPort::Input);

    qint64 bytesWritten = serialPort->write(command);

    if (bytesWritten == -1) {
        QMessageBox::warning(this, "Send Failed", "Failed to send command to serial port");
    } else {
        // 等待发送完成
        serialPort->waitForBytesWritten(100);

        QString hexString = command.toHex().toUpper();
        QString spacedHex;
        for (int i = 0; i < hexString.length(); i += 2) {
            if (!spacedHex.isEmpty()) spacedHex.append(' ');
            spacedHex.append(hexString.mid(i, 2));
        }

        logTextEdit->append(QString("[%1] Sent command: %2")
                           .arg(QDateTime::currentDateTime().toString("hh:mm:ss"))
                           .arg(spacedHex));

        // 发送命令后等待一段时间，避免干扰下位机数据发送
        QTimer::singleShot(50, this, [this]() {
            // 可选：重新读取数据
        });
    }
}

void ControlPanel::onLockDoor()
{
    QByteArray lockCommand;
    lockCommand.append(char(0x01));  // Lock command

    sendCommand(lockCommand);
}

void ControlPanel::onUnlockDoor()
{
    QByteArray unlockCommand;
    unlockCommand.append(char(0x02));  // Unlock command

    sendCommand(unlockCommand);
}

void ControlPanel::onBackClicked()
{
    qDebug() << "ControlPanel::onBackClicked - Starting cleanup...";

    // 停止定时器
    if (updateTimer && updateTimer->isActive()) {
        updateTimer->stop();
    }

    // 关闭串口
    if (serialPort && serialPort->isOpen()) {
        serialPort->close();
        QThread::msleep(100);
    }

    // 确保UI事件处理完成
    QApplication::processEvents();

    // 发射返回信号
    emit backToMain();

    // 延迟关闭窗口
    QTimer::singleShot(50, this, [this]() {
        qDebug() << "Closing ControlPanel window";
        this->accept();  // 使用 accept() 而不是 close()
    });
}

void ControlPanel::handleSerialError(QSerialPort::SerialPortError error)
{
    if (error == QSerialPort::NoError) return;

    QString errorMsg;

    switch (error) {
    case QSerialPort::DeviceNotFoundError:
        errorMsg = "Device not found";
        break;
    case QSerialPort::PermissionError:
        errorMsg = "Permission denied";
        break;
    case QSerialPort::OpenError:
        errorMsg = "Device already opened";
        break;
    case QSerialPort::ResourceError:
        errorMsg = "Device removed or resource error";
        break;
    default:
        errorMsg = "Unknown serial port error";
        break;
    }

    statusLabel->setText("Error: " + errorMsg);
    statusLabel->setStyleSheet("color: #e74c3c;");

    logTextEdit->append(QString("[%1] Serial port error: %2")
                       .arg(QDateTime::currentDateTime().toString("hh:mm:ss"))
                       .arg(errorMsg));

    // If connection lost, enable connect button
    if (error == QSerialPort::ResourceError) {
        connectBtn->setEnabled(true);
        disconnectBtn->setEnabled(false);
        lockBtn->setEnabled(false);
        unlockBtn->setEnabled(false);
        isConnected = false;
    }
}
