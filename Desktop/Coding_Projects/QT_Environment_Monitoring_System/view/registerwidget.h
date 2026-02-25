#ifndef REGISTERWIDGET_H
#define REGISTERWIDGET_H

#include "data/QtSQLop.h"
#include <QWidget>
#include <QIcon>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRegExp>
#include <QRegExpValidator>
#include <QMessageBox>
#include <QCryptographicHash>   // MD5

class RegisterWidget : public QWidget
{
    Q_OBJECT

public:
    RegisterWidget(QWidget *parent = nullptr);
    ~RegisterWidget();

    void initUI();      // 初始化窗口设置及控件
    void initConnect(); // 初始化信号槽连接

    static QString md5Hex(const QString &s) {
        QByteArray d = QCryptographicHash::hash(s.toUtf8(), QCryptographicHash::Md5);
        return QString::fromLatin1(d.toHex());
    }

private:
    // 基本信息
    QLabel *accLabel;
    QLineEdit *accEdit;       // 账号（user_account）
    QLabel *nickLabel;
    QLineEdit *nickEdit;      // 昵称（user_nickname）

    QLabel *pwdLabel;
    QLineEdit *pwdEdit;
    QLabel *confirmPwdLabel;
    QLineEdit *confirmPwdEdit;

    // 按钮
    QPushButton *registerBtn;
    QPushButton *cancelBtn;

public slots:
    void doRegister();
    void doCancel();

signals:
    // 返回刚注册的账号（回到登录页时自动填入账号）
    void backLogin(QString account);
};

#endif // REGISTERWIDGET_H
