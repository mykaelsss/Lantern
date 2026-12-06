#pragma once
#include <QMainWindow>

class QPlainTextEdit;
class QPushButton;
class QNetworkAccessManager;

class MainWindow : public QMainWindow {
  Q_OBJECT
public:
  MainWindow();

private:
  QPlainTextEdit *prompt_edit_ = nullptr;
  QPlainTextEdit *output_view_ = nullptr;
  QPushButton *send_button_ = nullptr;
  QPushButton *stop_button_ = nullptr;
  QNetworkAccessManager *network_manager_ = nullptr;
  void OnSendClicked();
  void OnPromptChanged();
};
