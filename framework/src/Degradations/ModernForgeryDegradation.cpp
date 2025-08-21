#include "ModernForgeryDegradation.hpp"

#include <opencv2/imgproc.hpp>
#include <opencv2/photo.hpp>
#include <random>
#include <algorithm>

namespace dc {

namespace ModernForgeryDegradation {

cv::Mat applyModernForgeryArtifacts(const cv::Mat &img, 
                                   int compressionLevel,
                                   float resampleFactor,
                                   float noiseLevel,
                                   float pixelationLevel)
{
  if (img.empty()) {
    return cv::Mat();
  }
  
  cv::Mat result = img.clone();
  
  // Apply JPEG compression artifacts
  if (compressionLevel < 100) {
    std::vector<uchar> buffer;
    std::vector<int> params = {cv::IMWRITE_JPEG_QUALITY, compressionLevel};
    cv::imencode(".jpg", result, buffer, params);
    result = cv::imdecode(buffer, cv::IMREAD_UNCHANGED);
  }
  
  // Apply resampling artifacts
  if (resampleFactor != 1.0f) {
    cv::Mat temp;
    cv::Size newSize(static_cast<int>(result.cols * resampleFactor), 
                     static_cast<int>(result.rows * resampleFactor));
    cv::resize(result, temp, newSize, 0, 0, cv::INTER_LINEAR);
    cv::resize(temp, result, result.size(), 0, 0, cv::INTER_LINEAR);
  }
  
  // Apply digital noise
  if (noiseLevel > 0.0f) {
    cv::Mat noise = cv::Mat::zeros(result.size(), result.type());
    cv::randn(noise, 0, noiseLevel * 255);
    cv::add(result, noise, result);
  }
  
  // Apply pixelation artifacts
  if (pixelationLevel > 1.0f) {
    cv::Mat temp;
    cv::Size smallSize(static_cast<int>(result.cols / pixelationLevel), 
                       static_cast<int>(result.rows / pixelationLevel));
    cv::resize(result, temp, smallSize, 0, 0, cv::INTER_NEAREST);
    cv::resize(temp, result, result.size(), 0, 0, cv::INTER_NEAREST);
  }
  
  return result;
}

cv::Mat applyInconsistentLighting(const cv::Mat &img,
                                 float lightingVariation,
                                 float shadowInconsistency)
{
  if (img.empty()) {
    return cv::Mat();
  }
  
  cv::Mat result = img.clone();
  
  // Create lighting variation map
  cv::Mat lightingMap = cv::Mat::ones(result.size(), CV_32F);
  
  // Add gradual lighting changes
  for (int y = 0; y < lightingMap.rows; ++y) {
    for (int x = 0; x < lightingMap.cols; ++x) {
      float variation = 1.0f + lightingVariation * 
        (std::sin(x * 0.01f) * std::cos(y * 0.01f));
      lightingMap.at<float>(y, x) = std::max(0.1f, std::min(2.0f, variation));
    }
  }
  
  // Apply lighting variation
  if (result.channels() == 1) {
    cv::Mat temp;
    result.convertTo(temp, CV_32F);
    cv::multiply(temp, lightingMap, temp);
    temp.convertTo(result, CV_8U);
  } else {
    std::vector<cv::Mat> channels;
    cv::split(result, channels);
    for (auto& channel : channels) {
      cv::Mat temp;
      channel.convertTo(temp, CV_32F);
      cv::multiply(temp, lightingMap, temp);
      temp.convertTo(channel, CV_8U);
    }
    cv::merge(channels, result);
  }
  
  // Add inconsistent shadows
  if (shadowInconsistency > 0.0f) {
    cv::Mat shadowMask = cv::Mat::zeros(result.size(), CV_8U);
    
    // Create random shadow patterns
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(0, 255);
    
    for (int i = 0; i < static_cast<int>(shadowInconsistency * 10); ++i) {
      cv::Point center(dis(gen) % result.cols, dis(gen) % result.rows);
      int radius = 20 + (dis(gen) % 50);
      cv::circle(shadowMask, center, radius, cv::Scalar(100), -1);
    }
    
    cv::GaussianBlur(shadowMask, shadowMask, cv::Size(21, 21), 0);
    
    // Apply shadows
    cv::Mat shadowEffect;
    shadowMask.convertTo(shadowEffect, CV_32F, -shadowInconsistency / 255.0f, 1.0f);
    
    if (result.channels() == 1) {
      cv::Mat temp;
      result.convertTo(temp, CV_32F, 1.0f / 255.0f);
      cv::multiply(temp, shadowEffect, temp);
      temp.convertTo(result, CV_8U, 255.0f);
    } else {
      std::vector<cv::Mat> channels;
      cv::split(result, channels);
      for (auto& channel : channels) {
        cv::Mat temp;
        channel.convertTo(temp, CV_32F, 1.0f / 255.0f);
        cv::multiply(temp, shadowEffect, temp);
        temp.convertTo(channel, CV_8U, 255.0f);
      }
      cv::merge(channels, result);
    }
  }
  
  return result;
}

cv::Mat applyFontInconsistencies(const cv::Mat &img,
                                float fontMixingLevel,
                                float scalingArtifacts)
{
  if (img.empty()) {
    return cv::Mat();
  }
  
  cv::Mat result = img.clone();
  
  // Apply scaling artifacts to simulate font manipulation
  if (scalingArtifacts > 0.0f) {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<> dis(0.0, 1.0);
    
    // Create regions with different scaling
    int numRegions = static_cast<int>(fontMixingLevel * 10) + 1;
    
    for (int i = 0; i < numRegions; ++i) {
      int x = static_cast<int>(dis(gen) * result.cols * 0.8);
      int y = static_cast<int>(dis(gen) * result.rows * 0.8);
      int w = static_cast<int>(result.cols * 0.2);
      int h = static_cast<int>(result.rows * 0.1);
      
      cv::Rect region(x, y, std::min(w, result.cols - x), std::min(h, result.rows - y));
      
      if (region.width > 0 && region.height > 0) {
        cv::Mat roi = result(region);
        cv::Mat temp;
        
        float scale = 1.0f + scalingArtifacts * (dis(gen) - 0.5f) * 0.4f;
        cv::Size newSize(static_cast<int>(roi.cols * scale), 
                        static_cast<int>(roi.rows * scale));
        
        cv::resize(roi, temp, newSize, 0, 0, cv::INTER_LINEAR);
        cv::resize(temp, roi, roi.size(), 0, 0, cv::INTER_LINEAR);
      }
    }
  }
  
  return result;
}

} // namespace ModernForgeryDegradation

} // namespace dc