#include "FakeDocumentDetectionTrainer.hpp"
#include "ModernForgeryDegradation.hpp"

#include <opencv2/imgproc.hpp>
#include <opencv2/photo.hpp>
#include <opencv2/imgcodecs.hpp>
#include <random>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>

namespace dc {

cv::Mat FakeDocumentDetectionTrainer::generateFakeDocument(
  const cv::Mat &originalDoc,
  const std::vector<ForgeryType> &forgeryTypes,
  const ForgeryParameters &params)
{
  if (originalDoc.empty()) {
    return cv::Mat();
  }
  
  cv::Mat result = originalDoc.clone();
  
  // Set random seed for reproducibility
  if (params.randomSeed >= 0) {
    cv::setRNGSeed(params.randomSeed);
  }
  
  // Apply each forgery type
  for (const auto& forgeryType : forgeryTypes) {
    switch (forgeryType) {
      case ForgeryType::DIGITAL_MANIPULATION:
        result = applyDigitalManipulation(result, params.intensity);
        break;
      case ForgeryType::PRINT_SCAN_FORGERY:
        result = applyPrintScanArtifacts(result, params.intensity);
        break;
      case ForgeryType::FONT_SUBSTITUTION:
        result = applyFontSubstitution(result, params.intensity);
        break;
      case ForgeryType::LIGHTING_INCONSISTENCY:
        result = applyLightingInconsistency(result, params.intensity);
        break;
      case ForgeryType::COMPRESSION_ARTIFACTS:
        result = applyCompressionArtifacts(result, params.intensity);
        break;
      case ForgeryType::MIXED_RESOLUTION:
        result = applyMixedResolution(result, params.intensity);
        break;
      case ForgeryType::COLOR_INCONSISTENCY:
        result = applyColorInconsistency(result, params.intensity);
        break;
      case ForgeryType::GEOMETRIC_DISTORTION:
        result = applyGeometricDistortion(result, params.intensity);
        break;
    }
  }
  
  return result;
}

bool FakeDocumentDetectionTrainer::createTrainingDataset(
  const std::vector<cv::Mat> &inputImages,
  const std::string &outputDir,
  int numVariationsPerImage,
  const ForgeryParameters &params)
{
  try {
    // Create output directories
    std::filesystem::create_directories(outputDir + "/authentic");
    std::filesystem::create_directories(outputDir + "/fake");
    std::filesystem::create_directories(outputDir + "/annotations");
    
    // Define forgery type combinations
    std::vector<std::vector<ForgeryType>> forgeryCominations = {
      {ForgeryType::DIGITAL_MANIPULATION},
      {ForgeryType::PRINT_SCAN_FORGERY},
      {ForgeryType::COMPRESSION_ARTIFACTS},
      {ForgeryType::LIGHTING_INCONSISTENCY},
      {ForgeryType::FONT_SUBSTITUTION},
      {ForgeryType::DIGITAL_MANIPULATION, ForgeryType::COMPRESSION_ARTIFACTS},
      {ForgeryType::PRINT_SCAN_FORGERY, ForgeryType::LIGHTING_INCONSISTENCY},
      {ForgeryType::MIXED_RESOLUTION, ForgeryType::COLOR_INCONSISTENCY}
    };
    
    std::ofstream labelFile(outputDir + "/labels.txt");
    int imageIndex = 0;
    
    for (size_t i = 0; i < inputImages.size(); ++i) {
      const cv::Mat& originalImg = inputImages[i];
      
      if (originalImg.empty()) continue;
      
      // Save authentic image
      std::string authFilename = "authentic_" + std::to_string(imageIndex) + ".png";
      cv::imwrite(outputDir + "/authentic/" + authFilename, originalImg);
      labelFile << "authentic/" << authFilename << " 0\n"; // 0 = authentic
      
      // Generate fake variations
      for (int var = 0; var < numVariationsPerImage; ++var) {
        ForgeryParameters varParams = params;
        varParams.randomSeed = imageIndex * 1000 + var; // Ensure reproducibility
        
        // Select random forgery combination
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_int_distribution<> dis(0, forgeryCominations.size() - 1);
        
        const auto& forgeryTypes = forgeryCominations[dis(gen)];
        
        // Generate fake document
        cv::Mat fakeDoc = generateFakeDocument(originalImg, forgeryTypes, varParams);
        
        // Save fake image
        std::string fakeFilename = "fake_" + std::to_string(imageIndex) + "_" + 
                                  std::to_string(var) + ".png";
        cv::imwrite(outputDir + "/fake/" + fakeFilename, fakeDoc);
        labelFile << "fake/" << fakeFilename << " 1\n"; // 1 = fake
        
        // Generate and save ground truth annotations
        auto groundTruth = generateGroundTruth(originalImg, fakeDoc, forgeryTypes);
        for (const auto& [key, mask] : groundTruth) {
          std::string annotationFilename = "annotation_" + std::to_string(imageIndex) + 
                                         "_" + std::to_string(var) + "_" + key + ".png";
          cv::imwrite(outputDir + "/annotations/" + annotationFilename, mask);
        }
      }
      
      imageIndex++;
    }
    
    labelFile.close();
    
    std::cout << "Training dataset created successfully!" << std::endl;
    std::cout << "Total images: " << imageIndex << " authentic, " 
              << (imageIndex * numVariationsPerImage) << " fake" << std::endl;
    
    return true;
    
  } catch (const std::exception& e) {
    std::cerr << "Error creating training dataset: " << e.what() << std::endl;
    return false;
  }
}

FakeDocumentDetectionTrainer::DetectionFeatures 
FakeDocumentDetectionTrainer::analyzeDocument(const cv::Mat &document)
{
  DetectionFeatures features;
  
  if (document.empty()) {
    return features;
  }
  
  // Extract various artifact features
  features = extractArtifactFeatures(document);
  
  // Create confidence map
  features.confidenceMap = createConfidenceMap(document, features);
  
  // Generate detection summary
  std::ostringstream summary;
  summary << "Document Analysis Results:\n";
  for (const auto& [artifact, score] : features.artifactScores) {
    summary << "- " << artifact << ": " << (score * 100) << "%\n";
  }
  features.detectionSummary = summary.str();
  
  return features;
}

std::map<std::string, cv::Mat> FakeDocumentDetectionTrainer::generateGroundTruth(
  const cv::Mat &originalDoc,
  const cv::Mat &fakeDoc,
  const std::vector<ForgeryType> &forgeryTypes)
{
  std::map<std::string, cv::Mat> groundTruth;
  
  if (originalDoc.empty() || fakeDoc.empty()) {
    return groundTruth;
  }
  
  // Create difference mask
  cv::Mat diff;
  cv::absdiff(originalDoc, fakeDoc, diff);
  cv::Mat diffGray;
  if (diff.channels() > 1) {
    cv::cvtColor(diff, diffGray, cv::COLOR_BGR2GRAY);
  } else {
    diffGray = diff;
  }
  
  // Threshold to create binary mask
  cv::Mat binaryMask;
  cv::threshold(diffGray, binaryMask, 10, 255, cv::THRESH_BINARY);
  
  // Morphological operations to clean up the mask
  cv::Mat kernel = cv::getStructuringElement(cv::MORPH_ELLIPSE, cv::Size(3, 3));
  cv::morphologyEx(binaryMask, binaryMask, cv::MORPH_CLOSE, kernel);
  cv::morphologyEx(binaryMask, binaryMask, cv::MORPH_OPEN, kernel);
  
  groundTruth["difference_mask"] = binaryMask;
  
  // Create forgery type specific masks
  for (const auto& forgeryType : forgeryTypes) {
    std::string typeName;
    switch (forgeryType) {
      case ForgeryType::DIGITAL_MANIPULATION:
        typeName = "digital_manipulation";
        break;
      case ForgeryType::PRINT_SCAN_FORGERY:
        typeName = "print_scan_forgery";
        break;
      case ForgeryType::FONT_SUBSTITUTION:
        typeName = "font_substitution";
        break;
      case ForgeryType::LIGHTING_INCONSISTENCY:
        typeName = "lighting_inconsistency";
        break;
      case ForgeryType::COMPRESSION_ARTIFACTS:
        typeName = "compression_artifacts";
        break;
      case ForgeryType::MIXED_RESOLUTION:
        typeName = "mixed_resolution";
        break;
      case ForgeryType::COLOR_INCONSISTENCY:
        typeName = "color_inconsistency";
        break;
      case ForgeryType::GEOMETRIC_DISTORTION:
        typeName = "geometric_distortion";
        break;
    }
    
    // For now, use the same difference mask for all types
    // In a more sophisticated implementation, each forgery type would have
    // its own specific detection and masking algorithm
    groundTruth[typeName] = binaryMask.clone();
  }
  
  return groundTruth;
}

// Private implementation methods
cv::Mat FakeDocumentDetectionTrainer::applyDigitalManipulation(const cv::Mat &img, float intensity)
{
  return ModernForgeryDegradation::applyModernForgeryArtifacts(
    img, 
    static_cast<int>(100 - intensity * 50), // Lower quality = more artifacts
    1.0f + intensity * 0.2f,               // Slight resampling
    intensity * 0.1f,                      // Digital noise
    1.0f                                   // No pixelation
  );
}

cv::Mat FakeDocumentDetectionTrainer::applyPrintScanArtifacts(const cv::Mat &img, float intensity)
{
  return ModernForgeryDegradation::applyModernForgeryArtifacts(
    img,
    static_cast<int>(100 - intensity * 30), // Moderate compression
    1.0f,                                   // No resampling
    intensity * 0.05f,                      // Scanner noise
    1.0f + intensity * 2.0f                 // Pixelation from scanning
  );
}

cv::Mat FakeDocumentDetectionTrainer::applyFontSubstitution(const cv::Mat &img, float intensity)
{
  return ModernForgeryDegradation::applyFontInconsistencies(
    img,
    intensity * 0.5f,  // Font mixing level
    intensity * 0.3f   // Scaling artifacts
  );
}

cv::Mat FakeDocumentDetectionTrainer::applyLightingInconsistency(const cv::Mat &img, float intensity)
{
  return ModernForgeryDegradation::applyInconsistentLighting(
    img,
    intensity * 0.4f,  // Lighting variation
    intensity * 0.3f   // Shadow inconsistency
  );
}

cv::Mat FakeDocumentDetectionTrainer::applyCompressionArtifacts(const cv::Mat &img, float intensity)
{
  cv::Mat result = img.clone();
  
  // Apply multiple compression cycles
  int quality = static_cast<int>(100 - intensity * 60);
  for (int i = 0; i < static_cast<int>(intensity * 3) + 1; ++i) {
    std::vector<uchar> buffer;
    std::vector<int> params = {cv::IMWRITE_JPEG_QUALITY, quality};
    cv::imencode(".jpg", result, buffer, params);
    result = cv::imdecode(buffer, cv::IMREAD_UNCHANGED);
  }
  
  return result;
}

cv::Mat FakeDocumentDetectionTrainer::applyMixedResolution(const cv::Mat &img, float intensity)
{
  cv::Mat result = img.clone();
  
  // Create regions with different resolutions
  std::random_device rd;
  std::mt19937 gen(rd());
  std::uniform_real_distribution<> dis(0.0, 1.0);
  
  int numRegions = static_cast<int>(intensity * 5) + 1;
  
  for (int i = 0; i < numRegions; ++i) {
    int x = static_cast<int>(dis(gen) * result.cols * 0.7);
    int y = static_cast<int>(dis(gen) * result.rows * 0.7);
    int w = static_cast<int>(result.cols * 0.3);
    int h = static_cast<int>(result.rows * 0.3);
    
    cv::Rect region(x, y, std::min(w, result.cols - x), std::min(h, result.rows - y));
    
    if (region.width > 10 && region.height > 10) {
      cv::Mat roi = result(region);
      cv::Mat temp;
      
      float scale = 0.3f + intensity * 0.4f; // Lower resolution
      cv::Size newSize(static_cast<int>(roi.cols * scale), 
                      static_cast<int>(roi.rows * scale));
      
      cv::resize(roi, temp, newSize, 0, 0, cv::INTER_AREA);
      cv::resize(temp, roi, roi.size(), 0, 0, cv::INTER_CUBIC);
    }
  }
  
  return result;
}

cv::Mat FakeDocumentDetectionTrainer::applyColorInconsistency(const cv::Mat &img, float intensity)
{
  if (img.channels() < 3) {
    return img.clone(); // Skip for grayscale images
  }
  
  cv::Mat result = img.clone();
  std::vector<cv::Mat> channels;
  cv::split(result, channels);
  
  // Apply different color adjustments to different regions
  std::random_device rd;
  std::mt19937 gen(rd());
  std::uniform_real_distribution<> dis(0.0, 1.0);
  
  int numRegions = static_cast<int>(intensity * 3) + 1;
  
  for (int i = 0; i < numRegions; ++i) {
    int x = static_cast<int>(dis(gen) * result.cols * 0.8);
    int y = static_cast<int>(dis(gen) * result.rows * 0.8);
    int w = static_cast<int>(result.cols * 0.4);
    int h = static_cast<int>(result.rows * 0.4);
    
    cv::Rect region(x, y, std::min(w, result.cols - x), std::min(h, result.rows - y));
    
    if (region.width > 0 && region.height > 0) {
      // Apply color shift to this region
      float colorShift = intensity * (dis(gen) - 0.5f) * 0.4f;
      
      for (size_t c = 0; c < channels.size(); ++c) {
        cv::Mat roi = channels[c](region);
        cv::Mat temp;
        roi.convertTo(temp, CV_32F);
        temp = temp * (1.0f + colorShift * (c == 0 ? 1 : c == 1 ? -0.5f : 0.5f));
        temp.convertTo(roi, CV_8U);
      }
    }
  }
  
  cv::merge(channels, result);
  return result;
}

cv::Mat FakeDocumentDetectionTrainer::applyGeometricDistortion(const cv::Mat &img, float intensity)
{
  cv::Mat result = img.clone();
  
  // Apply slight perspective transformation
  std::vector<cv::Point2f> srcPoints = {
    cv::Point2f(0, 0),
    cv::Point2f(img.cols - 1, 0),
    cv::Point2f(img.cols - 1, img.rows - 1),
    cv::Point2f(0, img.rows - 1)
  };
  
  float distortion = intensity * 20.0f; // Maximum distortion in pixels
  
  std::vector<cv::Point2f> dstPoints = {
    cv::Point2f(distortion, distortion),
    cv::Point2f(img.cols - 1 - distortion, distortion * 0.5f),
    cv::Point2f(img.cols - 1 - distortion * 0.5f, img.rows - 1 - distortion),
    cv::Point2f(distortion * 0.5f, img.rows - 1 - distortion * 0.5f)
  };
  
  cv::Mat perspectiveMatrix = cv::getPerspectiveTransform(srcPoints, dstPoints);
  cv::warpPerspective(result, result, perspectiveMatrix, result.size());
  
  return result;
}

FakeDocumentDetectionTrainer::DetectionFeatures 
FakeDocumentDetectionTrainer::extractArtifactFeatures(const cv::Mat &img)
{
  DetectionFeatures features;
  
  // Analyze compression artifacts
  cv::Mat gray;
  if (img.channels() > 1) {
    cv::cvtColor(img, gray, cv::COLOR_BGR2GRAY);
  } else {
    gray = img.clone();
  }
  
  // Detect JPEG compression artifacts using DCT analysis
  cv::Mat dct;
  gray.convertTo(dct, CV_32F);
  cv::dct(dct, dct);
  
  // Calculate compression artifact score based on DCT coefficients
  cv::Scalar meanDct = cv::mean(cv::abs(dct));
  features.artifactScores["compression_artifacts"] = 
    std::min(1.0f, static_cast<float>(meanDct[0]) / 1000.0f);
  
  // Detect noise patterns
  cv::Mat noise;
  cv::GaussianBlur(gray, noise, cv::Size(5, 5), 0);
  cv::absdiff(gray, noise, noise);
  cv::Scalar meanNoise = cv::mean(noise);
  features.artifactScores["noise_level"] = 
    std::min(1.0f, static_cast<float>(meanNoise[0]) / 50.0f);
  
  // Detect edge inconsistencies
  cv::Mat edges;
  cv::Canny(gray, edges, 50, 150);
  cv::Scalar edgeDensity = cv::mean(edges);
  features.artifactScores["edge_inconsistency"] = 
    std::min(1.0f, static_cast<float>(edgeDensity[0]) / 100.0f);
  
  // Simple suspicious region detection (areas with high variance)
  cv::Mat variance;
  cv::Mat mean, stddev;
  cv::meanStdDev(gray, mean, stddev);
  
  // Find regions with unusually high or low variance
  for (int y = 0; y < gray.rows - 50; y += 25) {
    for (int x = 0; x < gray.cols - 50; x += 25) {
      cv::Rect region(x, y, 50, 50);
      cv::Mat roi = gray(region);
      cv::Scalar roiMean, roiStddev;
      cv::meanStdDev(roi, roiMean, roiStddev);
      
      if (roiStddev[0] > stddev.at<double>(0) * 1.5 || 
          roiStddev[0] < stddev.at<double>(0) * 0.5) {
        features.suspiciousRegions.push_back(cv::Point2f(x + 25, y + 25));
      }
    }
  }
  
  return features;
}

cv::Mat FakeDocumentDetectionTrainer::createConfidenceMap(
  const cv::Mat &img, 
  const DetectionFeatures &features)
{
  cv::Mat confidenceMap = cv::Mat::ones(img.size(), CV_32F);
  
  // Reduce confidence around suspicious regions
  for (const auto& point : features.suspiciousRegions) {
    cv::circle(confidenceMap, cv::Point(static_cast<int>(point.x), static_cast<int>(point.y)), 
               25, cv::Scalar(0.3), -1);
  }
  
  // Apply Gaussian blur to smooth confidence transitions
  cv::GaussianBlur(confidenceMap, confidenceMap, cv::Size(21, 21), 0);
  
  // Convert to 8-bit for visualization
  cv::Mat result;
  confidenceMap.convertTo(result, CV_8U, 255.0);
  
  return result;
}

} // namespace dc