#pragma once
#include "message.h"
#include <QMainWindow>
#include <optional>
#include <string_view>
#include <vector>

class QTextEdit;
class QPushButton;
class QNetworkAccessManager;
class QString;
class QNetworkReply;
class EnterSubmitPlainTextEdit;
class QLabel;
class Database;
class Sidebar;

// The app's window: the sidebar of chats, the conversation, and the prompt
// box. Sends prompts to llama-server and streams its replies in.
class MainWindow : public QMainWindow {
  Q_OBJECT
public:
  // `db` must outlive the window.
  explicit MainWindow(Database &db);

private:
  static constexpr std::string_view kPrefix =
      "data: "; // this is the prefix llamaserver returns for response streams
  Database &db_;
  std::optional<qint64>
      chat_id_; // empty until the first message creates the chat
  std::vector<Message> history_; // everything sent to llama-server
  QString curr_reply_;           // the streamed reply, collected piece by piece
  // The reply being streamed. nullptr when idle, which is how the window
  // knows whether a response is in progress.
  QNetworkReply *curr_res_ = nullptr;
  QLabel *welcome_message_ = nullptr;
  EnterSubmitPlainTextEdit *prompt_edit_ = nullptr;
  QTextEdit *output_view_ = nullptr;
  QPushButton *send_button_ = nullptr;
  QPushButton *stop_button_ = nullptr;
  QNetworkAccessManager *network_manager_ = nullptr;
  Sidebar *sidebar_ = nullptr;
  std::optional<double> temperature_; // from the questionnaire; empty uses llama-server's default
  // Loads the chat's messages from the database and shows them.
  // Throws DatabaseError, leaving the current chat open.
  void OpenChat(qint64 id);
  // Shows an empty conversation. The chat is saved when the first message is
  // sent.
  void OpenNewChat();
  // Sets temperature_ from the questionnaire answers saved in the database.
  void LoadTemperature();
  // Shows the questionnaire, then saves its answers and updates temperature_.
  void OpenQuestionnaire();
  // Saves the prompt, sends the whole conversation to llama-server and starts
  // streaming the reply into the output view.
  void OnSubmit();
  // Cancels the reply being streamed. What arrived so far is still saved.
  void OnStopClicked();
  // Starts a new paragraph at the end of the output view. User messages are
  // right-aligned, replies and errors left-aligned.
  void CreateMessageBlock(Qt::Alignment alignment = Qt::AlignLeft);
  // Adds text to the last paragraph, and keeps the view scrolled to the
  // bottom if it already was.
  void AppendToMessageBlock(const QString &text);
  // Shows Send or Stop depending on whether a reply is streaming, and
  // enables Send only when CanSubmit() is true.
  void UpdatePromptButtons();
  // True when no reply is streaming and the prompt isn't blank.
  bool CanSubmit() const;
};
