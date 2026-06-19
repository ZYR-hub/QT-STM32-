#ifndef CONTROL_PANEL_H
#define CONTROL_PANEL_H

#include <QDialog>
#include <QSerialPort>
#include <QTimer>
#include <QMap>
#include <QLabel>
#include <QPushButton>
#include <QTextEdit>
#include <QComboBox>
#include <QByteArray>
#include <QCloseEvent>  // 添加这行
#include <QThread>      // 添加这行
#include <QApplication> // 添加这行

// Sensor data structure
#pragma pack(push, 1)
struct SensorData {
    uint8_t type;  // Data type: 0-temperature, 1-door lock status, 2-humidity
    union {
        float temp;
        uint8_t lock_state;
        float humi;
    } data;
};
#pragma pack(pop)

class ControlPanel : public QDialog
{
    Q_OBJECT

public:
    explicit ControlPanel(const QString &username, QWidget *parent = nullptr);
    ~ControlPanel();

protected:
    void closeEvent(QCloseEvent *event) override;  // 添加这行
    bool eventFilter(QObject *obj, QEvent *event) override;  // 添加这行

signals:
    void backToMain();  // 确保这个信号存在

private slots:
    void readSerialData();
    void handleSerialError(QSerialPort::SerialPortError error);
    void onLockDoor();
    void onUnlockDoor();
    void onBackClicked();
    void updateSensorDisplay();

private:
    void setupUI();
    void initSerialPort();
    void parseSensorData(const QByteArray &data);
    void sendCommand(const QByteArray &command);
    void connectToSerialPort(const QString &portName, int baudRate);
    bool isValidSensorData(const SensorData &data);

    // UI members
    QLabel *titleLabel;
    QLabel *userLabel;
    QLabel *tempLabel;
    QLabel *humiLabel;
    QLabel *lockStateLabel;
    QLabel *statusLabel;
    QPushButton *lockBtn;
    QPushButton *unlockBtn;
    QPushButton *backBtn;
    QTextEdit *logTextEdit;
    QComboBox *portComboBox;
    QComboBox *baudComboBox;
    QPushButton *connectBtn;
    QPushButton *disconnectBtn;

    // Serial port members
    QSerialPort *serialPort;
    QByteArray dataBuffer;
    QTimer *updateTimer;

    // Data
    QString currentUsername;
    float currentTemperature;
    float currentHumidity;
    int currentLockState;  // 0: locked, 1: unlocked

    // Serial port configuration
    QString serialPortName;
    int baudRate;
    bool isConnected;
};

#endif // CONTROL_PANEL_H
