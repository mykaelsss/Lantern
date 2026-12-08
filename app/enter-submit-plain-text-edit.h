#pragma once
#include <QPlainTextEdit>

class QKeyEvent;
class QWidget;

class EnterSubmitPlainTextEdit : public QPlainTextEdit {
  Q_OBJECT
public:
  explicit EnterSubmitPlainTextEdit(QWidget *parent = nullptr);

signals:
  void EnterKeyPressed();

protected:
  void keyPressEvent(QKeyEvent *e) override;
};
