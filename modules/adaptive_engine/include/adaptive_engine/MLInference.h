#pragma once

#include "Common.h"
#include <memory>
#include <string>

namespace ase {

/// Optional ML inference via ONNX Runtime.
/// Predicts parameter offsets from a feature vector.
/// Degrades gracefully if ONNX is unavailable.
class MLInference
{
public:
    MLInference();
    ~MLInference();

    /// Load an ONNX model from file. Returns false on failure.
    bool loadModel(const std::string& modelPath);

    /// Returns true if a model is loaded and ready.
    bool isReady() const;

    /// Run inference: feature vector → parameter offsets.
    /// Returns a zero-initialised ParameterVector if ML is disabled/unavailable.
    ParameterVector predict(const FeatureVector& features) const;

    /// Unload the current model.
    void unload();

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace ase
