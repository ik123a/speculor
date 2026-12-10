#include "speculor/core/config.hpp"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <gtest/gtest.h>

namespace {

class ConfigRoundTripTest : public testing::Test {
protected:
    std::filesystem::path scratch = std::filesystem::temp_directory_path() /
        ("speculor-config-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));

    void SetUp() override {
        ASSERT_TRUE(std::filesystem::create_directory(scratch));
    }

    void TearDown() override {
        std::filesystem::remove_all(scratch);
    }

    std::string write(const std::string& filename, const std::string& text) const {
        const auto path = scratch / filename;
        std::ofstream file(path);
        file << text;
        return path.string();
    }
};

TEST_F(ConfigRoundTripTest, YamlAndJsonRetainTypedValuesAndDefaults) {
    const auto yaml = speculor::Config::from_yaml(write("config.yaml",
        "input_queue_size: 128\nenable_persistence: false\ndefault_threshold: 0.42\n"
        "detectors:\n  - type: bloom\n    parameters:\n      capacity: 500\n"));
    EXPECT_EQ(yaml.input_queue_size, 128u);
    EXPECT_FALSE(yaml.enable_persistence);
    EXPECT_DOUBLE_EQ(yaml.default_threshold, 0.42);
    EXPECT_EQ(yaml.thread_pool_size, speculor::Config{}.thread_pool_size);
    ASSERT_EQ(yaml.detectors.size(), 1u);
    EXPECT_EQ(yaml.detectors[0].parameters.at("capacity"), "500");

    const auto json = speculor::Config::from_json(write("config.json", yaml.to_json()));
    EXPECT_EQ(json.input_queue_size, yaml.input_queue_size);
    EXPECT_EQ(json.enable_persistence, yaml.enable_persistence);
    EXPECT_DOUBLE_EQ(json.default_threshold, yaml.default_threshold);
    EXPECT_TRUE(json.plugin_paths.empty());
    EXPECT_EQ(json.detectors.at(0).parameters.at("capacity"), "500");

    const auto round_trip = speculor::Config::from_yaml(write("round_trip.yaml", json.to_yaml()));
    EXPECT_EQ(round_trip.input_queue_size, json.input_queue_size);
    EXPECT_EQ(round_trip.detectors.at(0).type, "bloom");
}

}  // namespace
