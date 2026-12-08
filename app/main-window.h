#pragma once
#include <QMainWindow>
#include <string_view>

class QPlainTextEdit;
class QTextEdit;
class QPushButton;
class QNetworkAccessManager;
class QString;
class QNetworkReply;

class MainWindow : public QMainWindow {
  Q_OBJECT
public:
  MainWindow();

private:
  static constexpr std::string_view kPrefix =
      "data: "; // this is the prefix llamaserver returns for response streams
  QNetworkReply *curr_res_ = nullptr;
  QPlainTextEdit *prompt_edit_ = nullptr;
  QTextEdit *output_view_ = nullptr;
  QPushButton *send_button_ = nullptr;
  QPushButton *stop_button_ = nullptr;
  QNetworkAccessManager *network_manager_ = nullptr;
  void OnSendClicked();
  void OnStopClicked();
  void CreateMessageBlock(Qt::Alignment alignment = Qt::AlignLeft);
  void AppendToMessageBlock(const QString &text);
  void UpdatePromptButtons();
};
