#include "config.h"
#include "model-load-error.h"
#include "transformer-weights.h"
#include <exception>
#include <fstream>
#include <iostream>
#include <string>

int main(int argc, char **argv) {
  if (argc < 2) {
    std::cerr << "usage: " << argv[0] << " <model_path>\n";
    return 1;
  }
  std::string model_path = argv[1];
  std::ifstream model_file(model_path, std::ios::binary);
  try {
    if (!model_file) {
      throw ModelLoadError("could not open file");
    }
    Config config;

    model_file.read(reinterpret_cast<char *>(&config), sizeof(config));
    if (!model_file) {
      throw ModelLoadError("file is too short to contain the header");
    }

    TransformerWeights weights(config, model_file);

    model_file.close();
  } catch (const ModelLoadError &e) {
    // every load error prints as: failed to load model <path>: <reason>
    std::cerr << "failed to load model " << model_path << ": " << e.what()
              << "\n";
    return 1;
  } catch (const std::exception &e) {
    std::cerr << "failed to load model " << model_path
              << ": unexpected error: " << e.what() << "\n";
    return 1;
  }

  return 0;
}
