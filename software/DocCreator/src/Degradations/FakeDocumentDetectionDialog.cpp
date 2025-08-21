#include "FakeDocumentDetectionDialog.hpp"
#include "Utils/ImageUtils.hpp"

#include <QApplication>
#include <QDir>
#include <QStandardPaths>
#include <QThread>
#include <QFuture>
#include <QtConcurrent>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>

FakeDocumentDetectionDialog::FakeDocumentDetectionDialog(QWidget *parent)
  : QDialog(parent)
  , m_tabWidget(nullptr)
  , m_parametersTab(nullptr)
  , m_intensitySlider(nullptr)
  , m_subtletySlider(nullptr)
  , m_randomSeedSpinBox(nullptr)
  , m_preserveReadabilityCheckBox(nullptr)
  , m_forgeryTypesGroup(nullptr)
  , m_previewTab(nullptr)
  , m_originalImageLabel(nullptr)
  , m_fakeImageLabel(nullptr)
  , m_confidenceMapLabel(nullptr)
  , m_loadDocumentButton(nullptr)
  , m_updatePreviewButton(nullptr)
  , m_trainingTab(nullptr)
  , m_inputDirLabel(nullptr)
  , m_outputDirLabel(nullptr)
  , m_selectInputDirButton(nullptr)
  , m_selectOutputDirButton(nullptr)
  , m_variationsSpinBox(nullptr)
  , m_generateButton(nullptr)
  , m_progressBar(nullptr)
  , m_logTextEdit(nullptr)
  , m_analysisTab(nullptr)
  , m_analysisResults(nullptr)
  , m_analyzeButton(nullptr)
  , m_saveResultsButton(nullptr)
{
  setupUI();
  setWindowTitle("Fake Document Detection Trainer");
  setMinimumSize(800, 600);
  resize(1000, 700);
}

FakeDocumentDetectionDialog::~FakeDocumentDetectionDialog()
{
}

void FakeDocumentDetectionDialog::setupUI()
{
  setLayout(new QVBoxLayout);
  
  m_tabWidget = new QTabWidget(this);
  layout()->addWidget(m_tabWidget);
  
  setupForgeryControls();
  setupPreviewArea();
  setupTrainingDataControls();
  setupAnalysisControls();
  
  // Add OK/Cancel buttons
  QHBoxLayout *buttonLayout = new QHBoxLayout;
  QPushButton *okButton = new QPushButton("OK", this);
  QPushButton *cancelButton = new QPushButton("Cancel", this);
  
  buttonLayout->addStretch();
  buttonLayout->addWidget(okButton);
  buttonLayout->addWidget(cancelButton);
  
  layout()->addItem(buttonLayout);
  
  connect(okButton, &QPushButton::clicked, this, &QDialog::accept);
  connect(cancelButton, &QPushButton::clicked, this, &QDialog::reject);
}

void FakeDocumentDetectionDialog::setupForgeryControls()
{
  m_parametersTab = new QWidget;
  m_tabWidget->addTab(m_parametersTab, "Forgery Parameters");
  
  QVBoxLayout *mainLayout = new QVBoxLayout(m_parametersTab);
  
  // Parameters Group
  QGroupBox *parametersGroup = new QGroupBox("Forgery Parameters");
  QGridLayout *parametersLayout = new QGridLayout(parametersGroup);
  
  // Intensity
  parametersLayout->addWidget(new QLabel("Intensity:"), 0, 0);
  m_intensitySlider = new QSlider(Qt::Horizontal);
  m_intensitySlider->setRange(0, 100);
  m_intensitySlider->setValue(50);
  parametersLayout->addWidget(m_intensitySlider, 0, 1);
  QLabel *intensityLabel = new QLabel("50%");
  parametersLayout->addWidget(intensityLabel, 0, 2);
  
  // Subtlety
  parametersLayout->addWidget(new QLabel("Subtlety:"), 1, 0);
  m_subtletySlider = new QSlider(Qt::Horizontal);
  m_subtletySlider->setRange(0, 100);
  m_subtletySlider->setValue(30);
  parametersLayout->addWidget(m_subtletySlider, 1, 1);
  QLabel *subtletyLabel = new QLabel("30%");
  parametersLayout->addWidget(subtletyLabel, 1, 2);
  
  // Random Seed
  parametersLayout->addWidget(new QLabel("Random Seed:"), 2, 0);
  m_randomSeedSpinBox = new QSpinBox;
  m_randomSeedSpinBox->setRange(-1, 999999);
  m_randomSeedSpinBox->setValue(-1);
  m_randomSeedSpinBox->setSpecialValueText("Random");
  parametersLayout->addWidget(m_randomSeedSpinBox, 2, 1);
  
  // Preserve Readability
  m_preserveReadabilityCheckBox = new QCheckBox("Preserve Text Readability");
  m_preserveReadabilityCheckBox->setChecked(true);
  parametersLayout->addWidget(m_preserveReadabilityCheckBox, 3, 0, 1, 3);
  
  mainLayout->addWidget(parametersGroup);
  
  // Forgery Types Group
  m_forgeryTypesGroup = new QGroupBox("Forgery Types");
  QVBoxLayout *forgeryLayout = new QVBoxLayout(m_forgeryTypesGroup);
  
  // Create checkboxes for each forgery type
  using ForgeryType = dc::FakeDocumentDetectionTrainer::ForgeryType;
  
  std::vector<std::pair<ForgeryType, QString>> forgeryTypes = {
    {ForgeryType::DIGITAL_MANIPULATION, "Digital Manipulation"},
    {ForgeryType::PRINT_SCAN_FORGERY, "Print & Scan Artifacts"},
    {ForgeryType::FONT_SUBSTITUTION, "Font Substitution"},
    {ForgeryType::LIGHTING_INCONSISTENCY, "Lighting Inconsistency"},
    {ForgeryType::COMPRESSION_ARTIFACTS, "Compression Artifacts"},
    {ForgeryType::MIXED_RESOLUTION, "Mixed Resolution"},
    {ForgeryType::COLOR_INCONSISTENCY, "Color Inconsistency"},
    {ForgeryType::GEOMETRIC_DISTORTION, "Geometric Distortion"}
  };
  
  for (const auto& [type, name] : forgeryTypes) {
    QCheckBox *checkBox = new QCheckBox(name);
    checkBox->setChecked(true);
    m_forgeryCheckBoxes[type] = checkBox;
    forgeryLayout->addWidget(checkBox);
    
    connect(checkBox, &QCheckBox::toggled, this, &FakeDocumentDetectionDialog::onForgeryTypeToggled);
  }
  
  mainLayout->addWidget(m_forgeryTypesGroup);
  mainLayout->addStretch();
  
  // Connect signals
  connect(m_intensitySlider, &QSlider::valueChanged, this, &FakeDocumentDetectionDialog::onIntensityChanged);
  connect(m_subtletySlider, &QSlider::valueChanged, this, &FakeDocumentDetectionDialog::onSubtletyChanged);
  connect(m_intensitySlider, &QSlider::valueChanged, [intensityLabel](int value) {
    intensityLabel->setText(QString("%1%").arg(value));
  });
  connect(m_subtletySlider, &QSlider::valueChanged, [subtletyLabel](int value) {
    subtletyLabel->setText(QString("%1%").arg(value));
  });
}

void FakeDocumentDetectionDialog::setupPreviewArea()
{
  m_previewTab = new QWidget;
  m_tabWidget->addTab(m_previewTab, "Preview");
  
  QVBoxLayout *mainLayout = new QVBoxLayout(m_previewTab);
  
  // Load document button
  QHBoxLayout *loadLayout = new QHBoxLayout;
  m_loadDocumentButton = new QPushButton("Load Document");
  m_updatePreviewButton = new QPushButton("Update Preview");
  m_updatePreviewButton->setEnabled(false);
  
  loadLayout->addWidget(m_loadDocumentButton);
  loadLayout->addWidget(m_updatePreviewButton);
  loadLayout->addStretch();
  
  mainLayout->addLayout(loadLayout);
  
  // Image preview area
  QHBoxLayout *imageLayout = new QHBoxLayout;
  
  // Original image
  QVBoxLayout *originalLayout = new QVBoxLayout;
  originalLayout->addWidget(new QLabel("Original Document"));
  m_originalImageLabel = new QLabel;
  m_originalImageLabel->setMinimumSize(250, 300);
  m_originalImageLabel->setStyleSheet("border: 1px solid gray;");
  m_originalImageLabel->setAlignment(Qt::AlignCenter);
  m_originalImageLabel->setText("No document loaded");
  originalLayout->addWidget(m_originalImageLabel);
  
  // Fake image
  QVBoxLayout *fakeLayout = new QVBoxLayout;
  fakeLayout->addWidget(new QLabel("Generated Fake"));
  m_fakeImageLabel = new QLabel;
  m_fakeImageLabel->setMinimumSize(250, 300);
  m_fakeImageLabel->setStyleSheet("border: 1px solid gray;");
  m_fakeImageLabel->setAlignment(Qt::AlignCenter);
  m_fakeImageLabel->setText("No preview generated");
  fakeLayout->addWidget(m_fakeImageLabel);
  
  // Confidence map
  QVBoxLayout *confidenceLayout = new QVBoxLayout;
  confidenceLayout->addWidget(new QLabel("Confidence Map"));
  m_confidenceMapLabel = new QLabel;
  m_confidenceMapLabel->setMinimumSize(250, 300);
  m_confidenceMapLabel->setStyleSheet("border: 1px solid gray;");
  m_confidenceMapLabel->setAlignment(Qt::AlignCenter);
  m_confidenceMapLabel->setText("No analysis available");
  confidenceLayout->addWidget(m_confidenceMapLabel);
  
  imageLayout->addLayout(originalLayout);
  imageLayout->addLayout(fakeLayout);
  imageLayout->addLayout(confidenceLayout);
  
  mainLayout->addLayout(imageLayout);
  
  // Connect signals
  connect(m_loadDocumentButton, &QPushButton::clicked, this, &FakeDocumentDetectionDialog::onLoadDocument);
  connect(m_updatePreviewButton, &QPushButton::clicked, this, &FakeDocumentDetectionDialog::onPreviewUpdate);
}

void FakeDocumentDetectionDialog::setupTrainingDataControls()
{
  m_trainingTab = new QWidget;
  m_tabWidget->addTab(m_trainingTab, "Training Data Generation");
  
  QVBoxLayout *mainLayout = new QVBoxLayout(m_trainingTab);
  
  // Directory selection
  QGroupBox *dirGroup = new QGroupBox("Directories");
  QGridLayout *dirLayout = new QGridLayout(dirGroup);
  
  dirLayout->addWidget(new QLabel("Input Directory:"), 0, 0);
  m_inputDirLabel = new QLabel("Not selected");
  m_inputDirLabel->setStyleSheet("border: 1px solid gray; padding: 5px;");
  dirLayout->addWidget(m_inputDirLabel, 0, 1);
  m_selectInputDirButton = new QPushButton("Browse...");
  dirLayout->addWidget(m_selectInputDirButton, 0, 2);
  
  dirLayout->addWidget(new QLabel("Output Directory:"), 1, 0);
  m_outputDirLabel = new QLabel("Not selected");
  m_outputDirLabel->setStyleSheet("border: 1px solid gray; padding: 5px;");
  dirLayout->addWidget(m_outputDirLabel, 1, 1);
  m_selectOutputDirButton = new QPushButton("Browse...");
  dirLayout->addWidget(m_selectOutputDirButton, 1, 2);
  
  mainLayout->addWidget(dirGroup);
  
  // Generation parameters
  QGroupBox *genGroup = new QGroupBox("Generation Parameters");
  QGridLayout *genLayout = new QGridLayout(genGroup);
  
  genLayout->addWidget(new QLabel("Variations per Image:"), 0, 0);
  m_variationsSpinBox = new QSpinBox;
  m_variationsSpinBox->setRange(1, 20);
  m_variationsSpinBox->setValue(5);
  genLayout->addWidget(m_variationsSpinBox, 0, 1);
  
  mainLayout->addWidget(genGroup);
  
  // Generate button and progress
  QHBoxLayout *generateLayout = new QHBoxLayout;
  m_generateButton = new QPushButton("Generate Training Dataset");
  m_generateButton->setEnabled(false);
  generateLayout->addWidget(m_generateButton);
  generateLayout->addStretch();
  
  mainLayout->addLayout(generateLayout);
  
  m_progressBar = new QProgressBar;
  m_progressBar->setVisible(false);
  mainLayout->addWidget(m_progressBar);
  
  // Log area
  QLabel *logLabel = new QLabel("Generation Log:");
  mainLayout->addWidget(logLabel);
  m_logTextEdit = new QTextEdit;
  m_logTextEdit->setMaximumHeight(150);
  mainLayout->addWidget(m_logTextEdit);
  
  // Connect signals
  connect(m_selectInputDirButton, &QPushButton::clicked, [this]() {
    QString dir = QFileDialog::getExistingDirectory(this, "Select Input Directory");
    if (!dir.isEmpty()) {
      m_inputDirectory = dir.toStdString();
      m_inputDirLabel->setText(dir);
      updateGenerateButtonState();
    }
  });
  
  connect(m_selectOutputDirButton, &QPushButton::clicked, [this]() {
    QString dir = QFileDialog::getExistingDirectory(this, "Select Output Directory");
    if (!dir.isEmpty()) {
      m_outputDirectory = dir.toStdString();
      m_outputDirLabel->setText(dir);
      updateGenerateButtonState();
    }
  });
  
  connect(m_generateButton, &QPushButton::clicked, this, &FakeDocumentDetectionDialog::onGenerateTrainingData);
}

void FakeDocumentDetectionDialog::setupAnalysisControls()
{
  m_analysisTab = new QWidget;
  m_tabWidget->addTab(m_analysisTab, "Document Analysis");
  
  QVBoxLayout *mainLayout = new QVBoxLayout(m_analysisTab);
  
  // Analysis controls
  QHBoxLayout *controlLayout = new QHBoxLayout;
  m_analyzeButton = new QPushButton("Analyze Current Document");
  m_analyzeButton->setEnabled(false);
  m_saveResultsButton = new QPushButton("Save Analysis Results");
  m_saveResultsButton->setEnabled(false);
  
  controlLayout->addWidget(m_analyzeButton);
  controlLayout->addWidget(m_saveResultsButton);
  controlLayout->addStretch();
  
  mainLayout->addLayout(controlLayout);
  
  // Results area
  QLabel *resultsLabel = new QLabel("Analysis Results:");
  mainLayout->addWidget(resultsLabel);
  
  m_analysisResults = new QTextEdit;
  m_analysisResults->setReadOnly(true);
  mainLayout->addWidget(m_analysisResults);
  
  // Connect signals
  connect(m_analyzeButton, &QPushButton::clicked, this, &FakeDocumentDetectionDialog::onAnalyzeDocument);
  connect(m_saveResultsButton, &QPushButton::clicked, this, &FakeDocumentDetectionDialog::onSaveResults);
}

void FakeDocumentDetectionDialog::updateGenerateButtonState()
{
  bool canGenerate = !m_inputDirectory.empty() && !m_outputDirectory.empty();
  m_generateButton->setEnabled(canGenerate);
}

dc::FakeDocumentDetectionTrainer::ForgeryParameters 
FakeDocumentDetectionDialog::getForgeryParameters() const
{
  dc::FakeDocumentDetectionTrainer::ForgeryParameters params;
  params.intensity = m_intensitySlider->value() / 100.0f;
  params.subtlety = m_subtletySlider->value() / 100.0f;
  params.preserveReadability = m_preserveReadabilityCheckBox->isChecked();
  params.randomSeed = m_randomSeedSpinBox->value();
  
  return params;
}

std::vector<dc::FakeDocumentDetectionTrainer::ForgeryType> 
FakeDocumentDetectionDialog::getSelectedForgeryTypes() const
{
  std::vector<dc::FakeDocumentDetectionTrainer::ForgeryType> types;
  
  for (const auto& [type, checkBox] : m_forgeryCheckBoxes) {
    if (checkBox->isChecked()) {
      types.push_back(type);
    }
  }
  
  return types;
}

void FakeDocumentDetectionDialog::onIntensityChanged(int value)
{
  Q_UNUSED(value)
  if (!m_currentDocument.empty()) {
    updatePreview();
  }
}

void FakeDocumentDetectionDialog::onSubtletyChanged(int value)
{
  Q_UNUSED(value)
  if (!m_currentDocument.empty()) {
    updatePreview();
  }
}

void FakeDocumentDetectionDialog::onPreviewUpdate()
{
  updatePreview();
}

void FakeDocumentDetectionDialog::onGenerateTrainingData()
{
  if (m_inputDirectory.empty() || m_outputDirectory.empty()) {
    QMessageBox::warning(this, "Error", "Please select input and output directories.");
    return;
  }
  
  m_generateButton->setEnabled(false);
  m_progressBar->setVisible(true);
  m_progressBar->setRange(0, 0); // Indeterminate progress
  
  m_logTextEdit->append("Starting training data generation...");
  
  // Load images from input directory
  QDir inputDir(QString::fromStdString(m_inputDirectory));
  QStringList imageFilters;
  imageFilters << "*.png" << "*.jpg" << "*.jpeg" << "*.bmp" << "*.tiff";
  inputDir.setNameFilters(imageFilters);
  
  QStringList imageFiles = inputDir.entryList(QDir::Files);
  
  if (imageFiles.isEmpty()) {
    QMessageBox::warning(this, "Error", "No image files found in input directory.");
    m_generateButton->setEnabled(true);
    m_progressBar->setVisible(false);
    return;
  }
  
  m_logTextEdit->append(QString("Found %1 images to process").arg(imageFiles.size()));
  
  // Load images
  std::vector<cv::Mat> inputImages;
  for (const QString& filename : imageFiles) {
    QString fullPath = inputDir.absoluteFilePath(filename);
    cv::Mat img = cv::imread(fullPath.toStdString());
    if (!img.empty()) {
      inputImages.push_back(img);
      m_logTextEdit->append(QString("Loaded: %1").arg(filename));
    }
  }
  
  if (inputImages.empty()) {
    QMessageBox::warning(this, "Error", "Failed to load any images.");
    m_generateButton->setEnabled(true);
    m_progressBar->setVisible(false);
    return;
  }
  
  // Generate training dataset in a separate thread
  QFuture<bool> future = QtConcurrent::run([this, inputImages]() {
    return dc::FakeDocumentDetectionTrainer::createTrainingDataset(
      inputImages,
      m_outputDirectory,
      m_variationsSpinBox->value(),
      getForgeryParameters()
    );
  });
  
  // Wait for completion (in a real implementation, you'd want to use QFutureWatcher)
  bool success = future.result();
  
  m_progressBar->setVisible(false);
  m_generateButton->setEnabled(true);
  
  if (success) {
    m_logTextEdit->append("Training dataset generation completed successfully!");
    QMessageBox::information(this, "Success", "Training dataset generated successfully!");
  } else {
    m_logTextEdit->append("Training dataset generation failed!");
    QMessageBox::warning(this, "Error", "Failed to generate training dataset.");
  }
}

void FakeDocumentDetectionDialog::onAnalyzeDocument()
{
  if (m_currentDocument.empty()) {
    QMessageBox::warning(this, "Error", "Please load a document first.");
    return;
  }
  
  m_lastAnalysis = dc::FakeDocumentDetectionTrainer::analyzeDocument(m_currentDocument);
  m_analysisResults->setText(QString::fromStdString(m_lastAnalysis.detectionSummary));
  
  // Update confidence map display
  if (!m_lastAnalysis.confidenceMap.empty()) {
    m_currentConfidenceMap = m_lastAnalysis.confidenceMap;
    updateConfidenceMapDisplay();
  }
  
  m_saveResultsButton->setEnabled(true);
}

void FakeDocumentDetectionDialog::onLoadDocument()
{
  QString filename = QFileDialog::getOpenFileName(
    this,
    "Load Document",
    QString(),
    "Image Files (*.png *.jpg *.jpeg *.bmp *.tiff)"
  );
  
  if (!filename.isEmpty()) {
    m_currentDocument = cv::imread(filename.toStdString());
    
    if (!m_currentDocument.empty()) {
      updateOriginalImageDisplay();
      m_updatePreviewButton->setEnabled(true);
      m_analyzeButton->setEnabled(true);
      updatePreview();
    } else {
      QMessageBox::warning(this, "Error", "Failed to load the selected image.");
    }
  }
}

void FakeDocumentDetectionDialog::onSaveResults()
{
  if (m_lastAnalysis.detectionSummary.empty()) {
    QMessageBox::warning(this, "Error", "No analysis results to save.");
    return;
  }
  
  QString filename = QFileDialog::getSaveFileName(
    this,
    "Save Analysis Results",
    QString(),
    "Text Files (*.txt)"
  );
  
  if (!filename.isEmpty()) {
    QFile file(filename);
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
      QTextStream out(&file);
      out << QString::fromStdString(m_lastAnalysis.detectionSummary);
      QMessageBox::information(this, "Success", "Analysis results saved successfully!");
    } else {
      QMessageBox::warning(this, "Error", "Failed to save analysis results.");
    }
  }
}

void FakeDocumentDetectionDialog::onForgeryTypeToggled()
{
  if (!m_currentDocument.empty()) {
    updatePreview();
  }
}

void FakeDocumentDetectionDialog::updatePreview()
{
  if (m_currentDocument.empty()) {
    return;
  }
  
  auto forgeryTypes = getSelectedForgeryTypes();
  auto params = getForgeryParameters();
  
  m_currentFakeDocument = dc::FakeDocumentDetectionTrainer::generateFakeDocument(
    m_currentDocument, forgeryTypes, params
  );
  
  updateFakeImageDisplay();
  
  // Also update analysis
  m_lastAnalysis = dc::FakeDocumentDetectionTrainer::analyzeDocument(m_currentFakeDocument);
  m_currentConfidenceMap = m_lastAnalysis.confidenceMap;
  updateConfidenceMapDisplay();
}

void FakeDocumentDetectionDialog::updateOriginalImageDisplay()
{
  if (m_currentDocument.empty()) {
    return;
  }
  
  // Convert OpenCV Mat to QPixmap and display
  cv::Mat display;
  cv::resize(m_currentDocument, display, cv::Size(250, 300));
  
  QImage qimg;
  if (display.channels() == 3) {
    cv::cvtColor(display, display, cv::COLOR_BGR2RGB);
    qimg = QImage(display.data, display.cols, display.rows, display.step, QImage::Format_RGB888);
  } else {
    qimg = QImage(display.data, display.cols, display.rows, display.step, QImage::Format_Grayscale8);
  }
  
  m_originalImageLabel->setPixmap(QPixmap::fromImage(qimg));
}

void FakeDocumentDetectionDialog::updateFakeImageDisplay()
{
  if (m_currentFakeDocument.empty()) {
    return;
  }
  
  // Convert OpenCV Mat to QPixmap and display
  cv::Mat display;
  cv::resize(m_currentFakeDocument, display, cv::Size(250, 300));
  
  QImage qimg;
  if (display.channels() == 3) {
    cv::cvtColor(display, display, cv::COLOR_BGR2RGB);
    qimg = QImage(display.data, display.cols, display.rows, display.step, QImage::Format_RGB888);
  } else {
    qimg = QImage(display.data, display.cols, display.rows, display.step, QImage::Format_Grayscale8);
  }
  
  m_fakeImageLabel->setPixmap(QPixmap::fromImage(qimg));
}

void FakeDocumentDetectionDialog::updateConfidenceMapDisplay()
{
  if (m_currentConfidenceMap.empty()) {
    return;
  }
  
  // Convert confidence map to color map for better visualization
  cv::Mat colorMap;
  cv::resize(m_currentConfidenceMap, colorMap, cv::Size(250, 300));
  cv::applyColorMap(colorMap, colorMap, cv::COLORMAP_JET);
  cv::cvtColor(colorMap, colorMap, cv::COLOR_BGR2RGB);
  
  QImage qimg(colorMap.data, colorMap.cols, colorMap.rows, colorMap.step, QImage::Format_RGB888);
  m_confidenceMapLabel->setPixmap(QPixmap::fromImage(qimg));
}