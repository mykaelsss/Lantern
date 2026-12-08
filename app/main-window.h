#pragma once
#include <QMainWindow>
#include <string_view>

class QTextEdit;
class QPushButton;
class QNetworkAccessManager;
class QString;
class QNetworkReply;
class EnterSubmitPlainTextEdit;
class QLabel;

class MainWindow : public QMainWindow {
  Q_OBJECT
public:
  MainWindow();

private:
  static constexpr std::string_view kPrefix =
      "data: "; // this is the prefix llamaserver returns for response streams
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
