#pragma once
#include <QPlainTextEdit>

class QKeyEvent;
class QWidget;

// A multi-line text box where Enter submits and Shift+Enter adds a new line.
class EnterSubmitPlainTextEdit : public QPlainTextEdit {
  Q_OBJECT
public:
  explicit EnterSubmitPlainTextEdit(QWidget *parent = nullptr);

signals:
  // Enter was pressed without Shift. The text is left unchanged.
  void EnterKeyPressed();

protected:
  // Qt calls this for every key press while the box has focus.
  void keyPressEvent(QKeyEvent *e) override;
};
