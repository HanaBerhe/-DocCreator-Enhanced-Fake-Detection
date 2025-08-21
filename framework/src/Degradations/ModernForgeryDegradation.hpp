#ifndef MODERNFORGERYDEGRADATION_HPP
#define MODERNFORGERYDEGRADATION_HPP

#include <framework_global.h>
#include <opencv2/core/core.hpp>

namespace dc {

  namespace ModernForgeryDegradation {
  
    /**
     * Apply modern digital forgery artifacts to simulate common fake document techniques
     * 
     * @param img Input image (CV_8UC1, CV_8UC3, or CV_8UC4)
     * @param compressionLevel JPEG compression artifacts (0-100, higher = more artifacts)
     * @param resampleFactor Digital resampling artifacts (1.0 = no resampling)
     * @param noiseLevel Digital noise level (0.0-1.0)
     * @param pixelationLevel Pixelation artifacts from low-res scanning (1.0 = no pixelation)
     * @return Modified image with forgery artifacts
     */
    extern FRAMEWORK_EXPORT cv::Mat applyModernForgeryArtifacts(
      const cv::Mat &img, 
      int compressionLevel = 75,
      float resampleFactor = 1.0f,
      float noiseLevel = 0.1f,
      float pixelationLevel = 1.0f
    );
    
    /**
     * Apply inconsistent lighting artifacts common in forged documents
     * 
     * @param img Input image
     * @param lightingVariation Variation in lighting across document (0.0-1.0)
     * @param shadowInconsistency Inconsistent shadow patterns (0.0-1.0)
     * @return Modified image with lighting inconsistencies
     */
    extern FRAMEWORK_EXPORT cv::Mat applyInconsistentLighting(
      const cv::Mat &img,
      float lightingVariation = 0.3f,
      float shadowInconsistency = 0.2f
    );
    
    /**
     * Apply font inconsistency artifacts (mixed fonts, scaling issues)
     * 
     * @param img Input image
     * @param fontMixingLevel Level of font inconsistency (0.0-1.0)
     * @param scalingArtifacts Scaling artifacts from font manipulation (0.0-1.0)
     * @return Modified image with font inconsistencies
     */
    extern FRAMEWORK_EXPORT cv::Mat applyFontInconsistencies(
      const cv::Mat &img,
      float fontMixingLevel = 0.2f,
      float scalingArtifacts = 0.1f
    );

  } // namespace ModernForgeryDegradation

} // namespace dc

#endif // MODERNFORGERYDEGRADATION_HPP