#pragma once
#include "presets.h"
#include <QDialog>
#include <cstdint>
#include <optional>

class QButtonGroup;
class QLabel;
class QLineEdit;
class QPushButton;
class QWidget;

class QuestionnaireDialog : public QDialog {
  Q_OBJECT
public:
  struct Answers {
    presets::Use use;
    presets::Style style;
  };

  explicit QuestionnaireDialog(std::uint64_t ram_bytes,
                               QWidget *parent = nullptr);

  // The answers of the last Recommend click; empty if it was never clicked.
  std::optional<Answers> GetAnswers() const { return answers_; }

private:
  std::uint64_t ram_bytes_;
  std::optional<Answers> answers_;
  QButtonGroup *use_group_ = nullptr;
  QButtonGroup *style_group_ = nullptr;
  QPushButton *recommend_button_ = nullptr;
  QLabel *result_label_ = nullptr;
  QLineEdit *command_edit_ = nullptr;

  void UpdateRecommendButton();
  void OnRecommend();
};
