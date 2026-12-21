#ifndef RESTRICTEDKEYSEQUENCEEDIT_H
#define RESTRICTEDKEYSEQUENCEEDIT_H

#include <QKeySequenceEdit>
#include <QObject>
#include <QWidget>
#include <QKeyEvent>
#include <QSettings>
#include <QDir>

#include "globals.h"

class RestrictedKeySequenceEdit : public QKeySequenceEdit {
    Q_OBJECT

public:
    explicit RestrictedKeySequenceEdit(QWidget* parent = nullptr);

    bool trySetKeySequence(const QKeySequence& seq);

protected:
    void keyPressEvent(QKeyEvent* event) override;
    void keyReleaseEvent(QKeyEvent* event) override;

private:
    bool isValidCombination(const QKeySequence& seq) const;
    bool isValidAltDigit(const QKeySequence& seq) const;
    bool isValidCtrlShift(const QKeySequence& seq) const;
    bool isUsingCombination(const QKeySequence& seq) const;

    int normalizeKey(QKeyEvent* event) const;
    int m_modifierKeys;
};

#endif // RESTRICTEDKEYSEQUENCEEDIT_H
