#include "action.h"

Action::Action(WidgetAction* wdg, QObject *parent)
    : QObject{parent}
{
    this->wdg = wdg;
    m_keyHook = nullptr;
    m_mouseHook = nullptr;
}

void Action::start_Hook(){
    if(!wdg->getEnabled()){
        releaseHooks();
        return;
    }
    if(!wdg->getKey().isEmpty() && !(wdg->getKey() == "0")){
        releaseKeyHook();
        qDebug() << "Keyboard hook setted: " << wdg->getKey();
        m_keyHook = new QHotkey(QKeySequence::fromString(wdg->getKey()), true, this);
        connect(m_keyHook, &QHotkey::released, this, &Action::on_triggered, Qt::QueuedConnection);
    }
    if(wdg->getMouse()){
        releaseMouseHook();
        qDebug() << "Mouse hook setted: " << wdg->getMouse();
        m_mouseHook = new MouseButtonHook(wdg->getMouse(), this);
        Action::connect(m_mouseHook, &MouseButtonHook::released, this, &Action::on_triggered, Qt::QueuedConnection);
    }
}

void Action::on_triggered(){
    ScreenCapture* sc = new ScreenCapture;
    connect(sc, &ScreenCapture::captureScreenshot, this, &Action::on_ImageGrabbed);
    sc->setScreenshotOnly(true);
    sc->startCapture();
}


void Action::on_ImageGrabbed(const QPixmap& pix){
    if(pix.isNull()){
        qDebug()<<"Has no image after capturing";
        emit errorOccurred(tr("Изображение не получено"));
    }
    QString a = wdg->getAction();
    if(a == ACTION_MENU) {
        ActionMenu* am = new ActionMenu;
        am->setPath(m_promptPath);
        connect(am, &ActionMenu::triggered, this, [this, am, pix](llm::RequestParam p){
            QString prompt = llm::MultimodalPrompt(p, pix); // внедрение изображения в промпт и возврат сырого текстового промпта для посылки
            qDebug() << "Send after menu: " << p.filename;
            emit send(prompt, p.filename);
        });
        am->show();
    }
    else if (a == ACTION_SCREENSHOT){
        pix.save(m_screenshotPath + "/" + QDateTime::currentDateTime().toString("dd.MM.yyyy-hh.mm.ss")+".png", "PNG");
        qDebug() << "Screenshot saved: " << m_screenshotPath + "/" + QDateTime::currentDateTime().toString("dd.MM.yyyy-hh.mm.ss")+".png";
    }
    else {
        llm::RequestParam p;
        p.load(m_promptPath + "/" + a);
        QString prompt = llm::MultimodalPrompt(p, pix);
        qDebug()<<"Send " << p.filename;
        emit send(prompt, p.filename);
    }
}


//************************************************************************************



ActionGlobSelection::ActionGlobSelection(WidgetAction* wdg, QObject *parent)
    : Action{wdg, parent}
{

}

void ActionGlobSelection::start_Hook(){
    if(!wdg->getEnabled()){
        releaseHooks();
        return;
    }
    if(wdg->getMouse()){
        m_mouseHook = new MouseButtonHook(wdg->getMouse(), this);
        connect(m_mouseHook, &MouseButtonHook::mousePressed,
                this, &ActionGlobSelection::on_pressed, Qt::DirectConnection);
    }
}

void ActionGlobSelection::on_pressed(const QPoint& pos){
    m_rectangleGrabber = new RectangleGrabber(pos);
    connect(m_mouseHook, &MouseButtonHook::mouseMove, m_rectangleGrabber, &RectangleGrabber::on_move, Qt::QueuedConnection);
    connect(m_mouseHook, &MouseButtonHook::mouseReleased, m_rectangleGrabber, &RectangleGrabber::on_finish, Qt::QueuedConnection);
    connect(m_rectangleGrabber, &RectangleGrabber::captureFinished, this, &ActionGlobSelection::on_ImageGrabbed, Qt::QueuedConnection);
}














void Action::releaseKeyHook(){
    if(m_keyHook){
        delete m_keyHook;
        m_keyHook = nullptr;
    }
}

void Action::releaseMouseHook(){
    if(m_mouseHook){
        delete m_mouseHook;
        m_mouseHook = nullptr;
    }
}

void Action::releaseHooks(){
    releaseKeyHook();
    releaseMouseHook();
}

