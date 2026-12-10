#pragma once
#include "chat.h"
#include <QWidget>
#include <optional>
#include <vector>

class QListWidget;
class QPushButton;

// The left panel: New chat, the list of saved chats, and the button that
// opens the questionnaire.
class Sidebar : public QWidget {
  Q_OBJECT
public:
  explicit Sidebar(QWidget *parent = nullptr);
  // Replaces the list with these chats, in the given order.
  void SetChats(const std::vector<Chat> &chats);
  // Adds a new chat at the top (newest first) and selects it.
  void AddChat(const Chat &chat);
  // Highlights the chat with this id, or nothing if `id` is empty.
  void SelectChat(std::optional<qint64> id);

signals:
  void ChatSelected(qint64 id); // A chat in the list was clicked
  void NewChatClicked();
  void PickModelClicked();

private:
  QListWidget *list_ = nullptr;
  QPushButton *new_chat_button_ = nullptr;
  QPushButton *pick_model_button_ = nullptr;
};
