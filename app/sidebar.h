#pragma once
#include "chat.h"
#include <QWidget>
#include <optional>
#include <vector>

class QListWidget;
class QPushButton;

class Sidebar : public QWidget {
  Q_OBJECT
public:
  explicit Sidebar(QWidget *parent = nullptr);
  void SetChats(const std::vector<Chat> &chats);
  void AddChat(const Chat &chat);
  void SelectChat(std::optional<qint64> id);

signals:
  void ChatSelected(qint64 id);
  void NewChatClicked();
  void PickModelClicked();

private:
  QListWidget *list_ = nullptr;
  QPushButton *new_chat_button_ = nullptr;
  QPushButton *pick_model_button_ = nullptr;
};
