#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

constexpr int N = 8;
using Row = std::array<int8_t, N>;
using Scores = std::vector<std::vector<int32_t>>;   // [image][output]

struct Layer {
    int inputs, outputs;            // both multiples of N
    std::vector<int8_t> weights;    // [input][output]
    std::vector<int32_t> bias;
};

struct Image {
    int label;
    std::vector<int8_t> pixels;
};

struct Command {
    enum Kind { LoadWeights, Multiply } kind;
    Row values;
    int image = 0, output = 0;      // where the result of a Multiply goes
};

// ---- The compiler: cut the layer into 8 x 8 tiles, and reuse each tile for a whole batch.

std::vector<Command> compile(const Layer& layer, const std::vector<Image>& images, int batch) {
    std::vector<Command> program;
    const int count = images.size();

    for (int first = 0; first < count; first += batch)
        for (int in = 0; in < layer.inputs; in += N)
            for (int out = 0; out < layer.outputs; out += N) {
                for (int line = N - 1; line >= 0; line--) {   // the last line goes in first
                    Row row;
                    std::copy_n(&layer.weights[(in + line) * layer.outputs + out], N, row.begin());
                    program.push_back({Command::LoadWeights, row});
                }
                for (int i = first; i < std::min(first + batch, count); i++) {
                    Row row;
                    std::copy_n(&images[i].pixels[in], N, row.begin());
                    program.push_back({Command::Multiply, row, i, out});
                }
            }
    return program;
}

// ---- A stand-in for the hardware. It only understands the two commands.

class Accelerator {
    std::array<Row, N> weights{};

public:
    void load(const Row& row) {
        std::rotate(weights.rbegin(), weights.rbegin() + 1, weights.rend());   // move down one line
        weights[0] = row;
    }
    std::array<int32_t, N> multiply(const Row& in) const {
        std::array<int32_t, N> sum{};
        for (int r = 0; r < N; r++)
            for (int c = 0; c < N; c++) sum[c] += in[r] * weights[r][c];
        return sum;
    }
};

Scores run(const std::vector<Command>& program, const Layer& layer, size_t images) {
    Accelerator accelerator;
    Scores scores(images, layer.bias);
    for (const Command& c : program) {
        if (c.kind == Command::LoadWeights) { accelerator.load(c.values); continue; }
        const auto sum = accelerator.multiply(c.values);
        for (int i = 0; i < N; i++) scores[c.image][c.output + i] += sum[i];
    }
    return scores;
}

// ---- The same layer computed directly, to check the compiler.

Scores reference(const Layer& layer, const std::vector<Image>& images) {
    Scores scores(images.size(), layer.bias);
    for (size_t k = 0; k < images.size(); k++)
        for (int i = 0; i < layer.inputs; i++)
            for (int o = 0; o < layer.outputs; o++)
                scores[k][o] += images[k].pixels[i] * layer.weights[i * layer.outputs + o];
    return scores;
}

// ---- Files

std::ifstream open(const std::string& path) {
    std::ifstream file(path);
    if (!file) { std::cerr << "cannot open " << path << "\n"; std::exit(1); }
    return file;
}

template <class T>
std::vector<T> numbers(std::istream& file, int count) {
    std::vector<T> values(count);
    for (T& v : values) {
        int n;
        if (!(file >> n)) { std::cerr << "file too short\n"; std::exit(1); }
        v = static_cast<T>(n);
    }
    return values;
}

int main() {
    auto network = open("network.txt");
    const auto size = numbers<int>(network, 2);
    Layer layer{size[0], size[1], {}, {}};
    layer.weights = numbers<int8_t>(network, layer.inputs * layer.outputs);
    layer.bias = numbers<int32_t>(network, layer.outputs);

    auto digits = open("digits.txt");
    std::vector<Image> images(numbers<int>(digits, 1)[0]);
    for (Image& image : images) {
        image.label = numbers<int>(digits, 1)[0];
        image.pixels = numbers<int8_t>(digits, layer.inputs);
    }

    const Scores expected = reference(layer, images);
    for (int batch : {1, 8, 64}) {
        const auto program = compile(layer, images, batch);
        const Scores scores = run(program, layer, images.size());

        int correct = 0;
        for (size_t k = 0; k < images.size(); k++) {
            const auto best = std::max_element(scores[k].begin(), scores[k].begin() + 10);
            correct += best - scores[k].begin() == images[k].label;
        }
        std::cout << "batch " << batch << ": " << correct << " / " << images.size() << " correct, "
                  << program.size() / images.size() << " commands per image, "
                  << (scores == expected ? "exact" : "WRONG RESULT") << "\n";
        if (scores != expected) return 1;
    }
}
