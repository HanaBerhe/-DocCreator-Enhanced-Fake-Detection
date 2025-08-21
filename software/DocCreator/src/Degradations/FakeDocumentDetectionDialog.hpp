#ifndef FAKEDOCUMENTDETECTIONDIALOG_HPP
#define FAKEDOCUMENTDETECTIONDIALOG_HPP

#include <QDialog>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QLabel>
#include <QSlider>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QCheckBox>
#include <QComboBox>
#include <QPushButton>
#include <QProgressBar>
#include <QTextEdit>
#include <QGroupBox>
#include <QFileDialog>
#include <QMessageBox>
#include <QTabWidget>

#include <opencv2/core/core.hpp>
#include "Degradations/FakeDocumentDetectionTrainer.hpp"

class FakeDocumentDetectionDialog : public QDialog
{
  Q_OBJECT

public:
  explicit FakeDocumentDetectionDialog(QWidget *parent = nullptr);
  ~FakeDocumentDetectionDialog();

  // Get the configured parameters
  dc::FakeDocumentDetectionTrainer::ForgeryParameters getForgeryParameters() const;
  std::vector<dc::FakeDocumentDetectionTrainer::ForgeryType> getSelectedForgeryTypes() const;

private slots:
  void onIntensityChanged(int value);
  void onSubtletyChanged(int value);
  void onPreviewUpdate();
  void onGenerateTrainingData();
  void onAnalyzeDocument();
  void onLoadDocument();
  void onSaveResults();
  void onForgeryTypeToggled();

private:
  void setupUI();
  void setupForgeryControls();
  void setupPreviewArea();
  void setupTrainingDataControls();
  void setupAnalysisControls();
  
  void updatePreview();
  void updateParameterLabels();
  
  // UI Components
  QTabWidget *m_tabWidget;
  
  // Forgery Parameters Tab
  QWidget *m_parametersTab;
  QSlider *m_intensitySlider;
  QSlider *m_subtletySlider;
  QSpinBox *m_randomSeedSpinBox;
  QCheckBox *m_preserveReadabilityCheckBox;
  
  // Forgery Types
  QGroupBox *m_forgeryTypesGroup;
  std::map<dc::FakeDocumentDetectionTrainer::ForgeryType, QCheckBox*> m_forgeryCheckBoxes;
  
  // Preview Tab
  QWidget *m_previewTab;
  QLabel *m_originalImageLabel;
  QLabel *m_fakeImageLabel;
  QLabel *m_confidenceMapLabel;
  QPushButton *m_loadDocumentButton;
  QPushButton *m_updatePreviewButton;
  
  // Training Data Generation Tab
  QWidget *m_trainingTab;
  QLabel *m_inputDirLabel;
  QLabel *m_outputDirLabel;
  QPushButton *m_selectInputDirButton;
  QPushButton *m_selectOutputDirButton;
  QSpinBox *m_variationsSpinBox;
  QPushButton *m_generateButton;
  QProgressBar *m_progressBar;
  QTextEdit *m_logTextEdit;
  
  // Analysis Tab
  QWidget *m_analysisTab;
  QTextEdit *m_analysisResults;
  QPushButton *m_analyzeButton;
  QPushButton *m_saveResultsButton;
  
  // Data
  cv::Mat m_currentDocument;
  cv::Mat m_currentFakeDocument;
  cv::Mat m_currentConfidenceMap;
  std::string m_inputDirectory;
  std::string m_outputDirectory;
  dc::FakeDocumentDetectionTrainer::DetectionFeatures m_lastAnalysis;
};

#endif // FAKEDOCUMENTDETECTIONDIALOG_HPP