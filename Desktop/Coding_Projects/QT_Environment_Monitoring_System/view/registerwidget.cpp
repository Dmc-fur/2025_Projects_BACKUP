#include "registerwidget.h"
#include <QDebug>

RegisterWidget::RegisterWidget(QWidget *parent)
    : QWidget(parent)
{
    initUI();
    initConnect();
}

RegisterWidget::~RegisterWidget() {}

void RegisterWidget::initUI()
{
    // 窗口设置
    this->setWindowTitle("注册界面");
    this->setFixedSize(800, 500);
    this->setWindowIcon(QIcon(":/resources/images/player03.png"));

    // 背景图
    QPalette pelt(palette());
    pelt.setBrush(QPalette::Background, QBrush(QPixmap(":/resources/images/bg03.jpg").scaled(this->size())));
    this->setPalette(pelt);

    // 账号
    this->accLabel = new QLabel("账号", this);
    this->accLabel->setGeometry(200, 70, 80, 40);
    this->accLabel->setStyleSheet("color:red;font-size:24px;");

    this->accEdit = new QLineEdit(this);
    this->accEdit->setGeometry(320, 70, 200, 40);
    this->accEdit->setStyleSheet("color:#000;font-size:24px;border:1px solid black;border-radius:5px;");
    this->accEdit->setMaxLength(10);
    this->accEdit->setPlaceholderText("6-10位数字或字母");

    // 昵称
    this->nickLabel = new QLabel("昵称", this);
    this->nickLabel->setGeometry(200, 120, 80, 40);
    this->nickLabel->setStyleSheet("color:red;font-size:24px;");

    this->nickEdit = new QLineEdit(this);
    this->nickEdit->setGeometry(320, 120, 200, 40);
    this->nickEdit->setStyleSheet("color:#000;font-size:24px;border:1px solid black;border-radius:5px;");
    this->nickEdit->setMaxLength(10);
    this->nickEdit->setPlaceholderText("1-10位");

    // 密码
    this->pwdLabel = new QLabel("密码", this);
    this->pwdLabel->setGeometry(200, 180, 80, 40);
    this->pwdLabel->setStyleSheet("color:red;font-size:24px;");

    this->pwdEdit = new QLineEdit(this);
    this->pwdEdit->setGeometry(320, 180, 200, 40);
    this->pwdEdit->setStyleSheet("color:#000;font-size:24px;border:1px solid black;border-radius:5px;");
    this->pwdEdit->setEchoMode(QLineEdit::Password);
    this->pwdEdit->setMaxLength(10);
    this->pwdEdit->setPlaceholderText("6-10位字符");

    // 确认密码
    this->confirmPwdLabel = new QLabel("确认密码", this);
    this->confirmPwdLabel->setGeometry(200, 230, 100, 40);
    this->confirmPwdLabel->setStyleSheet("color:red;font-size:24px;");

    this->confirmPwdEdit = new QLineEdit(this);
    this->confirmPwdEdit->setGeometry(320, 230, 200, 40);
    this->confirmPwdEdit->setStyleSheet("color:#000;font-size:24px;border:1px solid black;border-radius:5px;");
    this->confirmPwdEdit->setEchoMode(QLineEdit::Password);
    this->confirmPwdEdit->setMaxLength(10);
    this->confirmPwdEdit->setPlaceholderText("再次输入密码");

    // 按钮
    this->registerBtn = new QPushButton("注册", this);
    this->registerBtn->setGeometry(260, 300, 100, 40);
    this->registerBtn->setStyleSheet("color:rgb(20,20,20);background-color:skyblue;font-size:20px;");

    this->cancelBtn = new QPushButton("取消", this);
    this->cancelBtn->setGeometry(420, 300, 100, 40);
    this->cancelBtn->setStyleSheet("color:rgb(20,20,20);background-color:lightgray;font-size:20px;");
}

void RegisterWidget::initConnect()
{
    connect(this->registerBtn, SIGNAL(clicked()), this, SLOT(doRegister()));
    connect(this->cancelBtn,   SIGNAL(clicked()), this, SLOT(doCancel()));
}

void RegisterWidget::doRegister()
{
    QString account  = this->accEdit->text().trimmed();
    QString nickname = this->nickEdit->text().trimmed();
    QString pwd      = this->pwdEdit->text().trimmed();
    QString confirm  = this->confirmPwdEdit->text().trimmed();

    // 基础校验
    if (account.isEmpty() || nickname.isEmpty() || pwd.isEmpty() || confirm.isEmpty()) {
        QMessageBox::warning(this, "注册失败", "信息不能为空！");
        return;
    }
    if (account.length() < 6 || account.length() > 10) {
        QMessageBox::warning(this, "注册失败", "账号长度必须为6-10位！");
        return;
    }
    if (nickname.length() < 1 || nickname.length() > 10) {
        QMessageBox::warning(this, "注册失败", "昵称长度必须为1-10位！");
        return;
    }
    if (pwd.length() < 6 || pwd.length() > 10) {
        QMessageBox::warning(this, "注册失败", "密码长度必须为6-10位！");
        return;
    }
    if (pwd != confirm) {
        QMessageBox::warning(this, "注册失败", "两次输入的密码不一致！");
        this->pwdEdit->clear();
        this->confirmPwdEdit->clear();
        return;
    }

    if (!QtSQLop::open()) {
        QMessageBox::critical(this, "数据库错误", "打开数据库失败： " + QtSQLop::lastError());
        return;
    }

    // 查重
    if (QtSQLop::usernameExists(account)) {
        QMessageBox::warning(this, "注册失败", "账号已存在，请更换一个。");
        return;
    }

    // 写入（密码 MD5）
    const QString md5 = md5Hex(pwd);
    if (!QtSQLop::registerUser(account, nickname, md5)) {
        QMessageBox::critical(this, "注册失败", "写入数据库失败： " + QtSQLop::lastError());
        return;
    }

    QMessageBox::information(this, "注册成功",
                             QString("用户注册成功！\n\n账号：%1\n昵称：%2").arg(account, nickname));

    emit backLogin(account);  // 回到登录页并自动填入账号
}

void RegisterWidget::doCancel()
{
    emit backLogin(QString()); // 传空，表示取消
}
