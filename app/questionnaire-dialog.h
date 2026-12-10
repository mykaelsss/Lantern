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

// "Help me pick a model": asks what the user wants a model for and how
// creative it should be, then recommends a model and temperature for this
// computer's memory.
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
  std::uint64_t ram_bytes_; // Total RAM, used to pick a model that fits
  std::optional<Answers> answers_;
  QButtonGroup *use_group_ = nullptr;
  QButtonGroup *style_group_ = nullptr;
  QPushButton *recommend_button_ = nullptr;
  QLabel *result_label_ = nullptr;
  // The llama-server command. A read-only line edit so it can be copied.
  QLineEdit *command_edit_ = nullptr;

  // Enables Recommend only once both questions are answered.
  void UpdateRecommendButton();
  // Saves the answers in answers_ and shows the recommendation.
  void OnRecommend();
};
