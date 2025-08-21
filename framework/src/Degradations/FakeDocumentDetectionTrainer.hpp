#ifndef FAKEDOCUMENTDETECTIONTRAINER_HPP
#define FAKEDOCUMENTDETECTIONTRAINER_HPP

#include <framework_global.h>
#include <opencv2/core/core.hpp>
#include <string>
#include <vector>
#include <map>

namespace dc {

  /**
   * Comprehensive fake document detection training data generator
   * Combines multiple degradation techniques to create realistic fake document artifacts
   */
  class FRAMEWORK_EXPORT FakeDocumentDetectionTrainer {
  public:
    
    enum class ForgeryType {
      DIGITAL_MANIPULATION,    // Copy-paste, digital editing
      PRINT_SCAN_FORGERY,     // Print and scan artifacts
      FONT_SUBSTITUTION,      // Font inconsistencies
      LIGHTING_INCONSISTENCY, // Inconsistent lighting/shadows
      COMPRESSION_ARTIFACTS,  // JPEG compression issues
      MIXED_RESOLUTION,       // Different resolution regions
      COLOR_INCONSISTENCY,    // Color space mismatches
      GEOMETRIC_DISTORTION    // Perspective/scaling issues
    };
    
    struct ForgeryParameters {
      float intensity = 0.5f;        // Overall forgery intensity (0.0-1.0)
      float subtlety = 0.3f;         // How subtle the forgery should be
      bool preserveReadability = true; // Maintain text readability
      int randomSeed = -1;           // For reproducible results
    };
    
    struct DetectionFeatures {
      std::vector<cv::Point2f> suspiciousRegions;
      std::map<std::string, float> artifactScores;
      cv::Mat confidenceMap;         // Per-pixel confidence of authenticity
      std::string detectionSummary;
    };
    
    /**
     * Generate a fake document with specified forgery types
     * 
     * @param originalDoc Original authentic document image
     * @param forgeryTypes Types of forgeries to apply
     * @param params Forgery parameters
     * @return Forged document image
     */
    static cv::Mat generateFakeDocument(
      const cv::Mat &originalDoc,
      const std::vector<ForgeryType> &forgeryTypes,
      const ForgeryParameters &params = ForgeryParameters()
    );
    
    /**
     * Create training dataset with authentic and fake document pairs
     * 
     * @param inputImages Vector of authentic document images
     * @param outputDir Directory to save training data
     * @param numVariationsPerImage Number of fake variations per authentic image
     * @param params Forgery parameters
     * @return Success status
     */
    static bool createTrainingDataset(
      const std::vector<cv::Mat> &inputImages,
      const std::string &outputDir,
      int numVariationsPerImage = 5,
      const ForgeryParameters &params = ForgeryParameters()
    );
    
    /**
     * Analyze document for potential forgery artifacts (for validation)
     * 
     * @param document Document image to analyze
     * @return Detection features and confidence scores
     */
    static DetectionFeatures analyzeDocument(const cv::Mat &document);
    
    /**
     * Generate ground truth annotations for training
     * 
     * @param originalDoc Original document
     * @param fakeDoc Forged document
     * @param forgeryTypes Applied forgery types
     * @return Ground truth annotation data
     */
    static std::map<std::string, cv::Mat> generateGroundTruth(
      const cv::Mat &originalDoc,
      const cv::Mat &fakeDoc,
      const std::vector<ForgeryType> &forgeryTypes
    );
    
  private:
    static cv::Mat applyDigitalManipulation(const cv::Mat &img, float intensity);
    static cv::Mat applyPrintScanArtifacts(const cv::Mat &img, float intensity);
    static cv::Mat applyFontSubstitution(const cv::Mat &img, float intensity);
    static cv::Mat applyLightingInconsistency(const cv::Mat &img, float intensity);
    static cv::Mat applyCompressionArtifacts(const cv::Mat &img, float intensity);
    static cv::Mat applyMixedResolution(const cv::Mat &img, float intensity);
    static cv::Mat applyColorInconsistency(const cv::Mat &img, float intensity);
    static cv::Mat applyGeometricDistortion(const cv::Mat &img, float intensity);
    
    static DetectionFeatures extractArtifactFeatures(const cv::Mat &img);
    static cv::Mat createConfidenceMap(const cv::Mat &img, const DetectionFeatures &features);
  };

} // namespace dc

#endif // FAKEDOCUMENTDETECTIONTRAINER_HPP