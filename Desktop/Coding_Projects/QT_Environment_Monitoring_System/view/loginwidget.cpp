#include "loginwidget.h"
#include <QDebug>

void LoginWidget::paintEvent(QPaintEvent *event)
{
    QPainter paint(this);
    paint.drawPixmap(this->rect(), QPixmap(":/resources/images/bg03.jpg"));
}

LoginWidget::LoginWidget(QWidget *parent)
    : QWidget(parent), registerWidget(nullptr)
{
    initUI();
    initConnect();
}

LoginWidget::~LoginWidget()
{
    if (registerWidget) delete registerWidget;
}

void LoginWidget::initUI()
{
    /** 必须记得在这里就要创建注册界面，不然
     * connect(this->registerWidget, SIGNAL(backLogin()), this, SLOT(showLogin()));
     * 没有可用的注册页面及相关函数，链接了个寂寞    **/
    if (!this->registerWidget) {
        this->registerWidget = new RegisterWidget();
    }

    // 1. 初始化窗口设置
    this->setWindowTitle("登录界面");
    this->resize(800, 500); // 可放大缩小
    this->setWindowIcon(QIcon(":/resources/images/player03.png"));

    // 2. 控件与样式
    this->userLabel = new QLabel("用户名", this);
    this->userLabel->setGeometry(200, 80, 80, 50);
    this->userLabel->setStyleSheet("color:red;font-size:24px;");

    this->registBtn = new QPushButton("注册", this);
    this->registBtn->move(100, 320);
    this->registBtn->setStyleSheet("color:rgb(20,20,20);background-color:skyblue;");

    this->loginBtn = new QPushButton("登录", this);
    this->loginBtn->move(350, 320);
    this->loginBtn->setStyleSheet("color:rgb(20,20,20);background-color:skyblue;");

    this->cancelBtn = new QPushButton("返回", this);
    this->cancelBtn->move(600, 320);
    this->cancelBtn->setStyleSheet("color:rgb(20,20,20);background-color:skyblue;");

    // 用户名输入框（账号）
    this->userEdit = new QLineEdit(this);
    this->userEdit->setGeometry(320, 80, 150, 40);
    this->userEdit->setStyleSheet("color:#000;font-size:24px;border:1px solid black;border-radius:5px;");

    // 密码
    this->pwdLabel = new QLabel("密码", this);
    this->pwdLabel->setGeometry(200, 160, 80, 50);
    this->pwdLabel->setStyleSheet("color:red;font-size:24px;");

    QRegExp regExp("[A-Za-z0-9_]{6,10}");
    QRegExpValidator *validator = new QRegExpValidator(regExp, this);

    this->pwdEdit = new QLineEdit("", this);
    this->pwdEdit->setGeometry(320, 160, 150, 40);
    this->pwdEdit->setStyleSheet("color:#000;font-size:24px;border:1px solid black;border-radius:5px;");
    this->pwdEdit->setEchoMode(QLineEdit::Password);
    this->pwdEdit->setMaxLength(10);
    this->pwdEdit->setValidator(validator);

    // 验证码
    QLabel *captchaPrompt = new QLabel("验证码", this);
    captchaPrompt->setGeometry(200, 240, 80, 50);
    captchaPrompt->setStyleSheet("color:red;font-size:24px;");

    this->captchaEdit = new QLineEdit(this);
    this->captchaEdit->setGeometry(320, 240, 100, 40);
    this->captchaEdit->setStyleSheet("color:#000;font-size:24px;border:1px solid black;border-radius:5px;");
    this->captchaEdit->setMaxLength(4);

    this->captchaLabel = new QLabel(this);
    this->captchaLabel->setGeometry(430, 240, 80, 40);
    this->captchaLabel->setAlignment(Qt::AlignCenter);
    this->captchaLabel->setStyleSheet("background-color:white;color:blue;font-size:20px;border:1px solid black;");

    this->refreshCaptchaBtn = new QPushButton("刷新", this);
    this->refreshCaptchaBtn->setGeometry(520, 240, 60, 40);
    this->refreshCaptchaBtn->setStyleSheet("color:rgb(20,20,20);background-color:lightgray;");

    refreshCaptcha();                 // 初始验证码
    this->captchaLabel->setFixedSize(80, 40);
    this->captchaLabel->setScaledContents(true);
}

// 生成验证码图片
static QPixmap makeCaptchaPixmap(const QString &text, QSize size = QSize(80, 40))
{
    QImage img(size, QImage::Format_ARGB32);
    img.fill(Qt::white);

    QPainter painter(&img);
    painter.setRenderHint(QPainter::Antialiasing, true);

    // 文本
    QFont font("Arial", 20, QFont::Bold);
    painter.setFont(font);
    painter.setPen(QPen(Qt::blue));
    QRect rect(QPoint(0,0), size);
    painter.drawText(rect, Qt::AlignCenter, text);

    // 干扰线
    for (int i = 0; i < 4; ++i) {
        painter.setPen(QPen(QColor(qrand() % 256, qrand() % 256, qrand() % 256), 1));
        painter.drawLine(qrand() % size.width(),  qrand() % size.height(),
                         qrand() % size.width(),  qrand() % size.height());
    }
    // 干扰点
    painter.setPen(QPen(QColor(qrand() % 256, qrand() % 256, qrand() % 256), 1));
    for (int i = 0; i < 50; ++i) {
        painter.drawPoint(qrand() % size.width(), qrand() % size.height());
    }

    // 边框
    painter.setPen(QPen(Qt::black, 1));
    painter.drawRect(rect.adjusted(0,0,-1,-1));

    painter.end();
    return QPixmap::fromImage(img);
}

QString LoginWidget::generateCaptcha()
{
    // 生成4位随机验证码（数字）
    const QString chars = "0123456789";
    QString captcha;
    qsrand(QTime::currentTime().msec());
    for (int i = 0; i < 4; ++i) {
        captcha.append(chars.at(qrand() % chars.length()));
    }
    return captcha;
}

void LoginWidget::refreshCaptcha()
{
    currentCaptcha = generateCaptcha();
    captchaLabel->setPixmap(makeCaptchaPixmap(currentCaptcha)); // 图片显示
}

void LoginWidget::initConnect()
{
    // 按钮点击
    connect(this->loginBtn,  SIGNAL(clicked()), this, SLOT(doLogin()));
    connect(this->refreshCaptchaBtn, SIGNAL(clicked()), this, SLOT(refreshCaptcha()));
    connect(this->registBtn, SIGNAL(clicked()), this, SLOT(doRegist()));
    connect(this->registerWidget, SIGNAL(backLogin(QString)), this, SLOT(showLogin(QString)));

    // 回车登录
    connect(this->userEdit,    SIGNAL(returnPressed()), this, SLOT(doLogin()));
    connect(this->pwdEdit,     SIGNAL(returnPressed()), this, SLOT(doLogin()));
    connect(this->captchaEdit, SIGNAL(returnPressed()), this, SLOT(doLogin()));

    // 取消 -> 直接关闭这个弹窗
    connect(cancelBtn, &QPushButton::clicked, this, &QWidget::close);
}

void LoginWidget::doLogin()
{
    QString account = this->userEdit->text().trimmed(); // user_account
    QString pwd     = this->pwdEdit->text().trimmed();

    // 验证码
    if (this->captchaEdit->text().trimmed() != currentCaptcha) {
        QMessageBox::warning(this, "登录失败", "验证码错误！");
        refreshCaptcha();
        return;
    }
    if (account.isEmpty() || pwd.isEmpty()) {
        QMessageBox::warning(this, "登录失败", "用户名和密码均不能为空！");
        return;
    }

    // 打开数据库（使用 .pro 里定义的 DB_PATH）
    if (!QtSQLop::open()) {
        const QString err = QtSQLop::lastError();
        qDebug() << "[DB] open failed:" << err;
        QMessageBox::critical(this, "数据库错误", "打开数据库失败： " + err);
        return;
    }
    // 密码转 MD5 与库对比
    const QString md5 = md5Hex(pwd);
    int userId = -1; QString nickname;
    if (QtSQLop::loginUser(account, md5, &userId, &nickname)) {
        QtSQLop::setUserStatus(account, 1); // 置在线
        QMessageBox::information(this, "登录成功", "欢迎回来，" + (nickname.isEmpty()?account:nickname) + "！");
        emit loginSuccess(userId, account, nickname);
        this->close();
    } else {
        QMessageBox::critical(this, "登录失败", "用户名或密码错误！");
        refreshCaptcha();  // 防穷举
    }
}

void LoginWidget::doRegist()
{
    if (!this->registerWidget) {
        this->registerWidget = new RegisterWidget();
        connect(this->registerWidget, SIGNAL(backLogin(QString)), this, SLOT(showLogin(QString)));
    }
    this->registerWidget->show();
    this->hide();
    this->registerWidget->activateWindow(); // 激活窗口
}

void LoginWidget::showLogin(QString id)
{
    this->registerWidget->close();
    if (!id.isEmpty()) {
        this->userEdit->setText(id);
    }
    this->show();
}
