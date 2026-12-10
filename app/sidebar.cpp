#include "sidebar.h"
#include <QFrame>
#include <QListWidget>
#include <QListWidgetItem>
#include <QPushButton>
#include <QVBoxLayout>

namespace {
// A list item showing the chat's title. The chat's id is stored in the
// item's Qt::UserRole data so a click can tell which chat it was.
QListWidgetItem *MakeItem(const Chat &chat) {
  QListWidgetItem *item{new QListWidgetItem(chat.title)};
  item->setData(Qt::UserRole, chat.id);
  return item;
}
} // namespace

Sidebar::Sidebar(QWidget *parent) : QWidget(parent) {
  setObjectName("sidebar");
  setFixedWidth(240);

  new_chat_button_ = new QPushButton("New chat");
  list_ = new QListWidget;
  list_->setFrameShape(QFrame::NoFrame);
  pick_model_button_ = new QPushButton("Help me pick a model");

  QVBoxLayout *layout{new QVBoxLayout(this)};
  layout->addWidget(new_chat_button_);
  layout->addWidget(list_, 1);
  layout->addWidget(pick_model_button_);

  connect(new_chat_button_, &QPushButton::clicked, this,
          &Sidebar::NewChatClicked);
  connect(pick_model_button_, &QPushButton::clicked, this,
          &Sidebar::PickModelClicked);
  connect(list_, &QListWidget::itemClicked, this,
          [this](QListWidgetItem *item) {
            emit ChatSelected(item->data(Qt::UserRole).toLongLong());
          });
}

void Sidebar::SetChats(const std::vector<Chat> &chats) {
  list_->clear();
  for (const Chat &chat : chats) {
    list_->addItem(MakeItem(chat));
  }
}

void Sidebar::AddChat(const Chat &chat) {
  QListWidgetItem *item{MakeItem(chat)};
  list_->insertItem(0, item);
  list_->setCurrentItem(item);
}

void Sidebar::SelectChat(std::optional<qint64> id) {
  for (int i = 0; i < list_->count(); ++i) {
    QListWidgetItem *item{list_->item(i)};
    if (id && item->data(Qt::UserRole).toLongLong() == *id) {
      list_->setCurrentItem(item);
      return;
    }
  }
  list_->setCurrentItem(nullptr);
}
