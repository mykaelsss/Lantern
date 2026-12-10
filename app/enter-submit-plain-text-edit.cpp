#include "enter-submit-plain-text-edit.h"
#include <QKeyEvent>

EnterSubmitPlainTextEdit::EnterSubmitPlainTextEdit(QWidget *parent)
    : QPlainTextEdit(parent) {}

void EnterSubmitPlainTextEdit::keyPressEvent(QKeyEvent *e) {
  // Key_Return is the main keyboard's key, Key_Enter the number pad's.
  if ((e->key() == Qt::Key_Return || e->key() == Qt::Key_Enter) &&
      !(e->modifiers() & Qt::ShiftModifier)) {
    emit EnterKeyPressed();
  } else {
    // Every other key types normally.
    QPlainTextEdit::keyPressEvent(e);
  }
}
