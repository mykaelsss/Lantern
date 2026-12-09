#pragma once
#include "message.h"
#include <QMainWindow>
#include <optional>
#include <string_view>

class QTextEdit;
class QPushButton;
class QNetworkAccessManager;
class QString;
class QNetworkReply;
class EnterSubmitPlainTextEdit;
class QLabel;
class Database;

class MainWindow : public QMainWindow {
  Q_OBJECT
public:
  explicit MainWindow(Database &db);

private:
  static constexpr std::string_view kPrefix =
      "data: "; // this is the prefix llamaserver returns for response streams
  Database &db_;
  std::optional<qint64>
      chat_id_; // empty until the first message creates the chat
  std::vector<Message> history_; // everything sent to llama-server
  QString curr_reply_;           // the streamed reply, collected piece by piece
  QNetworkReply *curr_res_ = nullptr;
  QLabel *welcome_message_ = nullptr;
  EnterSubmitPlainTextEdit *prompt_edit_ = nullptr;
  QTextEdit *output_view_ = nullptr;
  QPushButton *send_button_ = nullptr;
  QPushButton *stop_button_ = nullptr;
  QNetworkAccessManager *network_manager_ = nullptr;
  void OnSubmit();
  void OnStopClicked();
  void CreateMessageBlock(Qt::Alignment alignment = Qt::AlignLeft);
  void AppendToMessageBlock(const QString &text);
  void UpdatePromptButtons();
  bool CanSubmit() const;
};
