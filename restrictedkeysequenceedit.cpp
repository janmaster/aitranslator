#include "restrictedkeysequenceedit.h"

#include <QApplication>
#include <QDebug>

RestrictedKeySequenceEdit::RestrictedKeySequenceEdit(QWidget* parent)
    : QKeySequenceEdit(parent)
    , m_modifierKeys(0)
{
}

void RestrictedKeySequenceEdit::keyPressEvent(QKeyEvent* event)
{
    int key = event->key();

    // Игнорируем модификаторы сами по себе
    if (key == Qt::Key_Control || key == Qt::Key_Shift ||
        key == Qt::Key_Alt || key == Qt::Key_Meta) {
        m_modifierKeys |= event->modifiers();
        return;
    }

    // Escape/Delete/Backspace - очистка
    if (key == Qt::Key_Escape || key == Qt::Key_Delete || key == Qt::Key_Backspace) {
        clear();
        return;
    }

    // Tab - передаём дальше для навигации
    if (key == Qt::Key_Tab) {
        QKeySequenceEdit::keyPressEvent(event);
        return;
    }

    // Нормализуем код клавиши (кириллица → латиница)
    int normalizedKey = normalizeKey(event);

    int modifiers = event->modifiers();
    QKeySequence seq(modifiers | normalizedKey);

    if (isValidCombination(seq)) {
        setKeySequence(seq);
        emit editingFinished();
    } else {
        qDebug() << "Невалидная комбинация:" << seq.toString();
    }
}

void RestrictedKeySequenceEdit::keyReleaseEvent(QKeyEvent* event)
{
    int key = event->key();
    if (key == Qt::Key_Control || key == Qt::Key_Shift ||
        key == Qt::Key_Alt || key == Qt::Key_Meta) {
        m_modifierKeys &= ~event->modifiers();
    }
}

int RestrictedKeySequenceEdit::normalizeKey(QKeyEvent* event) const
{
#ifdef Q_OS_WIN
    // На Windows nativeVirtualKey возвращает виртуальный код клавиши (VK)
    // VK_A = 0x41, VK_0 = 0x30
    quint32 vk = event->nativeVirtualKey();

    if (vk >= 0x41 && vk <= 0x5A) {   // A-Z
        return Qt::Key_A + (vk - 0x41);
    }
    if (vk >= 0x30 && vk <= 0x39) {   // 0-9
        return Qt::Key_0 + (vk - 0x30);
    }
#endif

    return event->key();
}

bool RestrictedKeySequenceEdit::isValidCombination(const QKeySequence& seq) const
{
    return !isUsingCombination(seq) && (isValidAltDigit(seq) || isValidCtrlShift(seq));
}

bool RestrictedKeySequenceEdit::isUsingCombination(const QKeySequence& seq) const
{

    QSettings s = QSettings(m_confPath, QSettings::IniFormat);

    bool ret = false;
    QString tSeq = seq.toString();
    if( s.value("action0/key").toString() == tSeq ||
        s.value("action1/key").toString() == tSeq ||
        s.value("action2/key").toString() == tSeq ||
        s.value("action3/key").toString() == tSeq ||
        s.value("action4/key").toString() == tSeq ) ret = true;
    return ret;
}

bool RestrictedKeySequenceEdit::isValidAltDigit(const QKeySequence& seq) const
{
    if (seq.count() != 1) return false;

    int combined = seq[0].toCombined();
    int modifiers = combined & Qt::KeyboardModifierMask;
    int key = combined & ~Qt::KeyboardModifierMask;

    if (modifiers != Qt::AltModifier) return false;

    if (key >= Qt::Key_0 && key <= Qt::Key_9) return true;

    return false;
}

bool RestrictedKeySequenceEdit::isValidCtrlShift(const QKeySequence& seq) const
{
    if (seq.count() != 1) return false;

    int combined = seq[0].toCombined();
    int modifiers = combined & Qt::KeyboardModifierMask;
    int key = combined & ~Qt::KeyboardModifierMask;

    if (modifiers != (Qt::ControlModifier | Qt::ShiftModifier)) return false;

    if ((key >= Qt::Key_A && key <= Qt::Key_Z) ||
        (key >= Qt::Key_0 && key <= Qt::Key_9)) {
        return true;
    }

    return false;
}

bool RestrictedKeySequenceEdit::trySetKeySequence(const QKeySequence& seq)
{
    if (isValidCombination(seq)) {
        setKeySequence(seq);
        return true;
    }
    return false;
}
