#include <iostream>
#include <vector>
#include <opencv2/opencv.hpp>
#include "Degradations/FakeDocumentDetectionTrainer.hpp"

int main(int argc, char* argv[])
{
  if (argc < 2) {
    std::cout << "Usage: " << argv[0] << " <input_image_path> [output_directory]" << std::endl;
    std::cout << "Example: " << argv[0] << " document.png ./training_data/" << std::endl;
    return -1;
  }
  
  std::string inputPath = argv[1];
  std::string outputDir = (argc > 2) ? argv[2] : "./fake_detection_training/";
  
  // Load the input document
  cv::Mat originalDoc = cv::imread(inputPath);
  if (originalDoc.empty()) {
    std::cerr << "Error: Could not load image from " << inputPath << std::endl;
    return -1;
  }
  
  std::cout << "Loaded document: " << inputPath << std::endl;
  std::cout << "Image size: " << originalDoc.cols << "x" << originalDoc.rows << std::endl;
  
  // Set up forgery parameters
  dc::FakeDocumentDetectionTrainer::ForgeryParameters params;
  params.intensity = 0.6f;        // Medium intensity forgeries
  params.subtlety = 0.4f;         // Moderately subtle
  params.preserveReadability = true;
  params.randomSeed = 42;         // For reproducible results
  
  // Define different types of forgeries to test
  std::vector<std::vector<dc::FakeDocumentDetectionTrainer::ForgeryType>> forgeryTests = {
    // Single forgery types
    {dc::FakeDocumentDetectionTrainer::ForgeryType::DIGITAL_MANIPULATION},
    {dc::FakeDocumentDetectionTrainer::ForgeryType::PRINT_SCAN_FORGERY},
    {dc::FakeDocumentDetectionTrainer::ForgeryType::COMPRESSION_ARTIFACTS},
    {dc::FakeDocumentDetectionTrainer::ForgeryType::LIGHTING_INCONSISTENCY},
    
    // Combined forgery types
    {dc::FakeDocumentDetectionTrainer::ForgeryType::DIGITAL_MANIPULATION, 
     dc::FakeDocumentDetectionTrainer::ForgeryType::COMPRESSION_ARTIFACTS},
    {dc::FakeDocumentDetectionTrainer::ForgeryType::PRINT_SCAN_FORGERY,
     dc::FakeDocumentDetectionTrainer::ForgeryType::LIGHTING_INCONSISTENCY}
  };
  
  std::cout << "\nGenerating fake document variations..." << std::endl;
  
  // Generate fake documents with different forgery types
  for (size_t i = 0; i < forgeryTests.size(); ++i) {
    const auto& forgeryTypes = forgeryTests[i];
    
    // Generate fake document
    cv::Mat fakeDoc = dc::FakeDocumentDetectionTrainer::generateFakeDocument(
      originalDoc, forgeryTypes, params
    );
    
    // Save the fake document
    std::string filename = outputDir + "fake_document_" + std::to_string(i) + ".png";
    cv::imwrite(filename, fakeDoc);
    
    // Generate ground truth annotations
    auto groundTruth = dc::FakeDocumentDetectionTrainer::generateGroundTruth(
      originalDoc, fakeDoc, forgeryTypes
    );
    
    // Save ground truth masks
    for (const auto& [maskType, mask] : groundTruth) {
      std::string maskFilename = outputDir + "mask_" + std::to_string(i) + "_" + maskType + ".png";
      cv::imwrite(maskFilename, mask);
    }
    
    std::cout << "Generated fake document " << i << " with " << forgeryTypes.size() << " forgery types" << std::endl;
  }
  
  // Analyze the original document for comparison
  std::cout << "\nAnalyzing original document..." << std::endl;
  auto originalAnalysis = dc::FakeDocumentDetectionTrainer::analyzeDocument(originalDoc);
  std::cout << "Original Document Analysis:" << std::endl;
  std::cout << originalAnalysis.detectionSummary << std::endl;
  
  // Analyze one of the fake documents
  cv::Mat testFakeDoc = dc::FakeDocumentDetectionTrainer::generateFakeDocument(
    originalDoc, 
    {dc::FakeDocumentDetectionTrainer::ForgeryType::DIGITAL_MANIPULATION,
     dc::FakeDocumentDetectionTrainer::ForgeryType::COMPRESSION_ARTIFACTS}, 
    params
  );
  
  std::cout << "\nAnalyzing fake document..." << std::endl;
  auto fakeAnalysis = dc::FakeDocumentDetectionTrainer::analyzeDocument(testFakeDoc);
  std::cout << "Fake Document Analysis:" << std::endl;
  std::cout << fakeAnalysis.detectionSummary << std::endl;
  
  // Save confidence map
  if (!fakeAnalysis.confidenceMap.empty()) {
    cv::Mat colorMap;
    cv::applyColorMap(fakeAnalysis.confidenceMap, colorMap, cv::COLORMAP_JET);
    cv::imwrite(outputDir + "confidence_map.png", colorMap);
    std::cout << "Saved confidence map to: " << outputDir << "confidence_map.png" << std::endl;
  }
  
  // Create a comprehensive training dataset
  std::cout << "\nCreating comprehensive training dataset..." << std::endl;
  std::vector<cv::Mat> inputImages = {originalDoc};
  
  bool success = dc::FakeDocumentDetectionTrainer::createTrainingDataset(
    inputImages,
    outputDir + "training_dataset/",
    8,  // 8 variations per image
    params
  );
  
  if (success) {
    std::cout << "Training dataset created successfully!" << std::endl;
    std::cout << "Dataset location: " << outputDir << "training_dataset/" << std::endl;
    std::cout << "\nDataset structure:" << std::endl;
    std::cout << "- authentic/     : Original authentic documents" << std::endl;
    std::cout << "- fake/          : Generated fake documents" << std::endl;
    std::cout << "- annotations/   : Ground truth masks" << std::endl;
    std::cout << "- labels.txt     : Image labels (0=authentic, 1=fake)" << std::endl;
  } else {
    std::cerr << "Failed to create training dataset!" << std::endl;
    return -1;
  }
  
  std::cout << "\nFake document detection training data generation completed!" << std::endl;
  std::cout << "You can now use this data to train machine learning models for fake document detection." << std::endl;
  
  return 0;
}