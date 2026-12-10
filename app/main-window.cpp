#include "main-window.h"
#include "chat.h"
#include "database.h"
#include "enter-submit-plain-text-edit.h"
#include "hardware.h"
#include "message.h"
#include "presets.h"
#include "questionnaire-dialog.h"
#include "sidebar.h"
#include <QByteArray>
#include <QDebug>
#include <QFrame>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QMessageBox>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollBar>
#include <QString>
#include <QTextBlockFormat>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextEdit>
#include <QUrl>
#include <QVBoxLayout>
#include <QWidget>
#include <cstdint>
#include <vector>

namespace {
// Upward arrow and black square, used as the Send and Stop button labels.
constexpr auto kSendSymbol{"\u2191"};
constexpr auto kStopSymbol{"\u25A0"};
} // namespace

MainWindow::MainWindow(Database &db) : db_{db} {

  QWidget *widget{new QWidget};
  setCentralWidget(widget);

  network_manager_ = new QNetworkAccessManager(this);

  sidebar_ = new Sidebar;

  welcome_message_ = new QLabel("Hi, type a message when ready");
  welcome_message_->setObjectName("welcome_message");

  output_view_ = new QTextEdit;
  output_view_->setObjectName("output_view");
  output_view_->setReadOnly(true);
  output_view_->setFrameShape(QFrame::NoFrame);
  output_view_->setVisible(false);

  prompt_edit_ = new EnterSubmitPlainTextEdit;
  prompt_edit_->setPlaceholderText("Type a message...");
  // Tall enough for three lines of text plus the top and bottom margins.
  prompt_edit_->setFixedHeight(
      prompt_edit_->fontMetrics().lineSpacing() * 3 +
      static_cast<int>(prompt_edit_->document()->documentMargin()) * 2);
  prompt_edit_->setFrameShape(QFrame::NoFrame);

  send_button_ = new QPushButton(kSendSymbol);
  // On macOS, lay the button out by its own size instead of the larger
  // size the native style reserves around push buttons.
  send_button_->setAttribute(Qt::WA_LayoutUsesWidgetRect);
  send_button_->setObjectName("send_button");
  send_button_->setFixedSize(36, 36);
  send_button_->setToolTip("send message");

  stop_button_ = new QPushButton(kStopSymbol);
  stop_button_->setAttribute(Qt::WA_LayoutUsesWidgetRect);
  stop_button_->setObjectName("stop_button");
  stop_button_->setFixedSize(36, 36);
  stop_button_->setToolTip("stop response");

  connect(send_button_, &QPushButton::clicked, this, &MainWindow::OnSubmit);
  connect(stop_button_, &QPushButton::clicked, this,
          &MainWindow::OnStopClicked);
  connect(prompt_edit_, &EnterSubmitPlainTextEdit::EnterKeyPressed, this,
          &MainWindow::OnSubmit);
  connect(prompt_edit_, &QPlainTextEdit::textChanged, this,
          &MainWindow::UpdatePromptButtons);
  connect(sidebar_, &Sidebar::NewChatClicked, this, &MainWindow::OpenNewChat);
  connect(sidebar_, &Sidebar::PickModelClicked, this,
          &MainWindow::OpenQuestionnaire);
  connect(sidebar_, &Sidebar::ChatSelected, this, [this](qint64 id) {
    try {
      OpenChat(id);
    } catch (const DatabaseError &e) {
      CreateMessageBlock();
      AppendToMessageBlock(QString("could not open the chat: %1")
                               .arg(QString::fromUtf8(e.what())));
    }
  });
  // Runs once a reply ends, whether it finished, was stopped or failed.
  connect(network_manager_, &QNetworkAccessManager::finished, this,
          [this](QNetworkReply *reply) {
            curr_res_ = nullptr;
            UpdatePromptButtons();
            QNetworkReply::NetworkError error{reply->error()};
            // OperationCanceledError means the Stop button aborted it.
            bool finished_or_stopped{error == QNetworkReply::NoError ||
                                     error ==
                                         QNetworkReply::OperationCanceledError};

            if (!finished_or_stopped) {
              CreateMessageBlock();
              AppendToMessageBlock("could not connect to llama-server");
              qDebug() << reply->errorString();
            }

            // Save whatever arrived, including a partial reply that was
            // stopped.
            if (finished_or_stopped && !curr_reply_.isEmpty()) {
              Message reply_message{Role::kAssistant, curr_reply_};
              try {
                db_.CreateMessage(*chat_id_, reply_message);
                history_.push_back(reply_message);
              } catch (const DatabaseError &e) {
                CreateMessageBlock();
                AppendToMessageBlock(QString("could not save the reply: %1")
                                         .arg(QString::fromUtf8(e.what())));
              }
            }
            // Qt still uses the reply after this slot returns, so it can't be
            // deleted directly.
            reply->deleteLater();
          });

  QWidget *chat_container{new QWidget};
  chat_container->setMaximumWidth(800);

  QHBoxLayout *layout{new QHBoxLayout};
  layout->addWidget(sidebar_);
  // The stretches on either side center the chat column once it reaches
  // its maximum width.
  layout->addStretch(0);
  layout->addWidget(chat_container, 1);
  layout->addStretch(0);

  QFrame *prompt_container{new QFrame};
  prompt_container->setObjectName("prompt_container");
  prompt_container->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);

  QVBoxLayout *chat_col{new QVBoxLayout(chat_container)};
  chat_col->addStretch(0);
  chat_col->addWidget(welcome_message_, 0, Qt::AlignHCenter);
  chat_col->addWidget(output_view_, 1);
  chat_col->addWidget(prompt_container);
  chat_col->addStretch(0);

  QHBoxLayout *prompt_row{new QHBoxLayout(prompt_container)};
  prompt_row->setContentsMargins(8, 8, 8, 8);
  prompt_row->setSpacing(0);
  prompt_row->addWidget(prompt_edit_);
  prompt_row->addWidget(send_button_, 0, Qt::AlignBottom);
  prompt_row->addWidget(stop_button_, 0, Qt::AlignBottom);

  widget->setLayout(layout);

  // Reopen the most recent chat, if there is one.
  std::vector<Chat> chats{db_.GetChats()};
  sidebar_->SetChats(chats);
  if (!chats.empty()) {
    OpenChat(chats.front().id);
  }
  LoadTemperature();

  UpdatePromptButtons();
  setWindowTitle("Lantern");
  resize(1200, 800);
}

void MainWindow::OpenChat(qint64 id) {
  history_ = db_.GetMessages(id); // first, so a failure leaves the open chat
  chat_id_ = id;
  output_view_->clear();
  for (const Message &message : history_) {
    CreateMessageBlock(message.GetRole() == Role::kUser ? Qt::AlignRight
                                                        : Qt::AlignLeft);
    AppendToMessageBlock(message.GetContent());
  }
  output_view_->setVisible(!history_.empty());
  welcome_message_->setVisible(history_.empty());
  sidebar_->SelectChat(id);
}

void MainWindow::OpenNewChat() {
  chat_id_.reset(); // the next message creates the chat
  history_.clear();
  output_view_->clear();
  output_view_->setVisible(false);
  welcome_message_->setVisible(true);
  sidebar_->SelectChat(std::nullopt);
}

void MainWindow::LoadTemperature() {
  std::optional<QString> use{db_.GetSetting("use")};
  std::optional<QString> style{db_.GetSetting("style")};
  if (!use || !style) {
    return; // the questionnaire hasn't been answered
  }

  // ignore saved values that aren't known answers
  std::optional<presets::Use> parsed_use{presets::UseFromString(*use)};
  std::optional<presets::Style> parsed_style{presets::StyleFromString(*style)};
  if (parsed_use && parsed_style) {
    temperature_ = presets::Temperature(*parsed_use, *parsed_style);
  }
}

void MainWindow::OpenQuestionnaire() {
  std::uint64_t ram_bytes;
  try {
    ram_bytes = hardware::TotalRamBytes();
  } catch (const HardwareError &e) {
    QMessageBox::warning(this, "Lantern", QString::fromUtf8(e.what()));
    return;
  }

  QuestionnaireDialog dialog(ram_bytes, this);
  dialog.exec();

  std::optional<QuestionnaireDialog::Answers> answers{dialog.GetAnswers()};
  if (!answers) {
    return; // closed without a recommendation
  }

  try {
    db_.SetSetting("use", presets::ToString(answers->use));
    db_.SetSetting("style", presets::ToString(answers->style));
  } catch (const DatabaseError &e) {
    QMessageBox::warning(this, "Lantern",
                         QString("could not save your answers: %1")
                             .arg(QString::fromUtf8(e.what())));
  }
  temperature_ = presets::Temperature(answers->use, answers->style);
}

void MainWindow::OnSubmit() {
  if (!CanSubmit()) {
    return;
  }

  if (output_view_->document()->isEmpty()) {
    output_view_->setVisible(true);
    welcome_message_->setVisible(false);
  }

  QString prompt{prompt_edit_->toPlainText()};
  Message user_message{Role::kUser, prompt};
  try {
    if (!chat_id_) {
      // The title is the first line of the prompt, cut to 40 characters.
      QString title{prompt.trimmed().section('\n', 0, 0).left(40)};
      chat_id_ = db_.CreateChat(title);
      sidebar_->AddChat(Chat{*chat_id_, title});
    }
    db_.CreateMessage(*chat_id_, user_message);
  } catch (const DatabaseError &e) {
    CreateMessageBlock();
    AppendToMessageBlock(QString("could not save your message: %1")
                             .arg(QString::fromUtf8(e.what())));
    return;
  }
  // llama-server's OpenAI-compatible chat endpoint, on the port that
  // presets::Command tells it to use.
  QUrl url("http://localhost:9931/v1/chat/completions");
  QNetworkRequest req(url);
  req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

  history_.push_back(user_message);
  QJsonArray messages;
  std::optional<Role> prev_role;

  // Two user messages in a row happen when a reply failed or was stopped
  // before any text arrived. Chat templates like Gemma's require user and
  // assistant turns to alternate, so merge them into one user message.
  for (const Message &message : history_) {
    if (message.GetRole() == Role::kUser && prev_role == Role::kUser) {
      QJsonObject last{messages.last().toObject()};
      last["content"] =
          last["content"].toString() + "\n\n" + message.GetContent();
      messages[messages.size() - 1] = last;
    } else {
      messages.append(QJsonObject{{"role", role::ToString(message.GetRole())},
                                  {"content", message.GetContent()}});
    }
    prev_role = message.GetRole();
  }

  // stream: true makes llama-server send the reply in pieces as it is
  // generated, instead of all at once at the end.
  QJsonObject body{{"messages", messages}, {"stream", true}};
  if (temperature_) {
    body["temperature"] = *temperature_;
  }
  QNetworkReply *res =
      network_manager_->post(req, QJsonDocument(body).toJson());
  curr_res_ = res;
  curr_reply_.clear();

  CreateMessageBlock(Qt::AlignRight);
  AppendToMessageBlock(prompt);

  // Empty paragraph that the streamed reply is appended to.
  CreateMessageBlock();
  // The stream is server-sent events: each event is a "data: <json>" line
  // followed by a blank line, and the last one is "data: [DONE]". A network
  // chunk can end in the middle of an event, so unfinished text stays in
  // `buffer` (kept between calls, hence mutable) until the rest arrives.
  connect(res, &QNetworkReply::readyRead, this,
          [this, res, buffer = QByteArray()]() mutable {
            buffer += res->readAll();
            int pos;
            while (((pos = buffer.indexOf("\n\n")) != -1)) {
              QByteArray line = buffer.left(pos);
              buffer.remove(0, pos + 2);
              if (!line.startsWith(kPrefix)) {
                continue;
              }
              line = line.sliced(kPrefix.size());
              if (line == "[DONE]") {
                continue;
              }
              // Each event holds the next piece of text at
              // choices[0].delta.content.
              QJsonObject parsed_line = QJsonDocument::fromJson(line).object();
              QString parsed_content = parsed_line["choices"]
                                           .toArray()
                                           .at(0)
                                           .toObject()["delta"]
                                           .toObject()["content"]
                                           .toString();
              // Some events carry no text, like the first one (only the role)
              // and the last one (only the finish reason).
              if (parsed_content.isEmpty()) {
                continue;
              }
              AppendToMessageBlock(parsed_content);
              curr_reply_ += parsed_content;
            }
          });

  UpdatePromptButtons();
  prompt_edit_->clear();
}

void MainWindow::OnStopClicked() {
  if (curr_res_) {
    curr_res_->abort();
    CreateMessageBlock();
    AppendToMessageBlock("You stopped the response.");
  }
}

void MainWindow::CreateMessageBlock(Qt::Alignment alignment) {
  QTextCursor cursor(output_view_->document());
  QTextBlockFormat block_format;
  block_format.setAlignment(alignment);
  cursor.movePosition(QTextCursor::End);
  // An empty document already has one paragraph, so reuse it instead of
  // leaving a blank line at the top.
  if (output_view_->document()->isEmpty()) {
    cursor.setBlockFormat(block_format);
  } else {
    cursor.insertBlock(block_format);
  }
}

void MainWindow::AppendToMessageBlock(const QString &text) {
  QTextCursor cursor(output_view_->document());
  QScrollBar *scroll_bar = output_view_->verticalScrollBar();
  // Only follow new text if the user hasn't scrolled up to read. The 40
  // pixels of slack count "almost at the bottom" as at the bottom.
  bool at_bottom = scroll_bar->value() >= scroll_bar->maximum() - 40;
  cursor.movePosition(QTextCursor::End);
  cursor.insertText(text);
  if (at_bottom) {
    scroll_bar->setValue(scroll_bar->maximum());
  }
}

void MainWindow::UpdatePromptButtons() {
  send_button_->setVisible(curr_res_ == nullptr);
  send_button_->setEnabled(CanSubmit());
  stop_button_->setVisible(curr_res_ != nullptr);
  // Switching chats mid-reply would save the reply into the wrong chat.
  sidebar_->setEnabled(curr_res_ == nullptr);
}

bool MainWindow::CanSubmit() const {
  QString prompt{prompt_edit_->toPlainText()};
  return curr_res_ == nullptr && !prompt.trimmed().isEmpty();
}
