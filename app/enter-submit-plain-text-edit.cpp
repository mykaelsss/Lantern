#include "enter-submit-plain-text-edit.h"
#include <QKeyEvent>

EnterSubmitPlainTextEdit::EnterSubmitPlainTextEdit(QWidget *parent)
    : QPlainTextEdit(parent) {}

void EnterSubmitPlainTextEdit::keyPressEvent(QKeyEvent *e) {
  if ((e->key() == Qt::Key_Return || e->key() == Qt::Key_Enter) &&
      !(e->modifiers() & Qt::ShiftModifier)) {
    emit EnterKeyPressed();
  } else {
    QPlainTextEdit::keyPressEvent(e);
  }
}
