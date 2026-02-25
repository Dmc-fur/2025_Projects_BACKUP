#ifndef LOGINWIDGET_H
#define LOGINWIDGET_H

#include "registerwidget.h"
#include "data/QtSQLop.h"      // 改为当前项目的数据库封装
#include <QWidget>
#include <QIcon>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRegExp>              // 为了做密码验证
#include <QRegExpValidator>
#include <QMessageBox>
#include <QTime>                // 为了生成验证码
#include <QPaintEvent>
#include <QPainter>             // for paintEvent
#include <QList>
#include <QPixmap>
#include <QImage>
#include <QPen>
#include <QFont>
#include <QCryptographicHash>   // 计算 MD5

class LoginWidget : public QWidget
{
    Q_OBJECT

public:
    LoginWidget(QWidget *parent = nullptr);
    ~LoginWidget();

    void initUI();            // 初始化窗口设置及控件
    void initConnect();       // 初始化一些成员函数
    QString generateCaptcha();// 生成验证码
    static QString md5Hex(const QString &s) {
        // 统一转小写十六进制（32位）
        QByteArray d = QCryptographicHash::hash(s.toUtf8(), QCryptographicHash::Md5);
        return QString::fromLatin1(d.toHex());
    }

private:
    QLabel *userLabel;
    QLineEdit *userEdit;      // 账号（user_account）

    QLabel *pwdLabel;
    QLineEdit *pwdEdit;       // 密码（明文输入，这里转 MD5 再与库比对）

    QPushButton *loginBtn;
    QPushButton *registBtn;   // 注册
    QPushButton *cancelBtn;

    QLabel *captchaLabel;     // 验证码标签
    QLineEdit *captchaEdit;   // 验证码输入框
    QPushButton *refreshCaptchaBtn; // 刷新验证码按钮
    QString currentCaptcha;   // 当前验证码

    RegisterWidget *registerWidget;

public slots:                 // 槽函数区
    void doLogin();
    void refreshCaptcha();    // 刷新验证码
    void doRegist();
    void showLogin(QString id);

protected:
    void paintEvent(QPaintEvent *event);

signals:
    // 登录成功：把当前在线用户回传给外部
    void loginSuccess(int userId, const QString &account, const QString &nickname);
};

#endif // LOGINWIDGET_H
