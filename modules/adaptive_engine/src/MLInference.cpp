#include "adaptive_engine/MLInference.h"

#if ASE_ENABLE_ONNX
#include <onnxruntime_cxx_api.h>
#endif

namespace ase {

// ============================================================================
// PIMPL
// ============================================================================
struct MLInference::Impl
{
#if ASE_ENABLE_ONNX
    Ort::Env             env { ORT_LOGGING_LEVEL_WARNING, "ASE" };
    Ort::SessionOptions  sessionOptions;
    std::unique_ptr<Ort::Session> session;
    bool                 ready = false;
#else
    bool                 ready = false;
#endif
};

MLInference::MLInference()  : impl_(std::make_unique<Impl>()) {}
MLInference::~MLInference() = default;

bool MLInference::loadModel(const std::string& modelPath)
{
#if ASE_ENABLE_ONNX
    try
    {
        impl_->sessionOptions.SetIntraOpNumThreads(1);
        impl_->session = std::make_unique<Ort::Session>(
            impl_->env, modelPath.c_str(), impl_->sessionOptions);
        impl_->ready = true;
        return true;
    }
    catch (const Ort::Exception&)
    {
        impl_->ready = false;
        return false;
    }
#else
    juce::ignoreUnused(modelPath);
    return false;
#endif
}

bool MLInference::isReady() const
{
    return impl_->ready;
}

ParameterVector MLInference::predict(const FeatureVector& features) const
{
    ParameterVector offsets;

#if ASE_ENABLE_ONNX
    if (!impl_->ready) return offsets;

    // Pack feature vector into float array
    std::array<float, 15> input = {
        features.spectralCentroid, features.spectralTilt,
        features.energySub, features.energyLow, features.energyLowMid,
        features.energyPresence, features.energyAir,
        features.rmsShort, features.rmsLong, features.crestFactor,
        features.transientDensity,
        features.stereoCorrelation, features.midSideRatio,
        features.harmonicityIndex, features.highPartialEnergy
    };

    try
    {
        auto memoryInfo = Ort::MemoryInfo::CreateCpu(
            OrtAllocatorType::OrtArenaAllocator, OrtMemType::OrtMemTypeDefault);

        std::array<int64_t, 2> inputShape = { 1, static_cast<int64_t>(input.size()) };
        auto inputTensor = Ort::Value::CreateTensor<float>(
            memoryInfo, input.data(), input.size(),
            inputShape.data(), inputShape.size());

        const char* inputName  = "features";
        const char* outputName = "offsets";

        auto outputTensors = impl_->session->Run(
            Ort::RunOptions{nullptr},
            &inputName, &inputTensor, 1,
            &outputName, 1);

        const float* outputData = outputTensors[0].GetTensorData<float>();
        auto outputInfo = outputTensors[0].GetTensorTypeAndShapeInfo();
        size_t numOutputs = outputInfo.GetElementCount();

        // Map outputs to parameter offsets
        if (numOutputs > 0)  offsets.tiltDb          = outputData[0];
        if (numOutputs > 1)  offsets.lowShelfGainDb  = outputData[1];
        if (numOutputs > 2)  offsets.highShelfGainDb = outputData[2];
        if (numOutputs > 3)  offsets.compThresholdDb = outputData[3];
        if (numOutputs > 4)  offsets.compRatio       = outputData[4];
        if (numOutputs > 5)  offsets.satDrive        = outputData[5];
        if (numOutputs > 6)  offsets.stereoWidth     = outputData[6];
    }
    catch (const Ort::Exception&)
    {
        // Graceful degradation: return zero offsets
    }
#else
    juce::ignoreUnused(features);
#endif

    return offsets;
}

void MLInference::unload()
{
#if ASE_ENABLE_ONNX
    impl_->session.reset();
    impl_->ready = false;
#endif
}

} // namespace ase
