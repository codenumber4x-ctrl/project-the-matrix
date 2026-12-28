#include "adapters/febio/xplt.hpp"

#include <cmath>
#include <cstring>
#include <format>
#include <optional>
#include <span>
#include <stdexcept>
#include <string_view>

#include "core/files/atomic_write.hpp"

namespace matrix::febio {
namespace {

using Bytes = std::span<const char>;

// Numbers of the chunks, from FEBioPlot/FEBioPlotFile.h of FEBio 4.13
constexpr std::uint32_t kStart = 0x00464542, kRoot = 0x01000000, kHeader = 0x01010000,
                        kCompression = 0x01010004, kDictionary = 0x01020000, kItemType = 0x01020002,
                        kItemFormat = 0x01020003, kItemName = 0x01020004, kItemCount = 0x01020005,
                        kItemPart = 0x01020006, kNodal = 0x01023000, kDomain = 0x01024000,
                        kSurface = 0x01025000, kMesh = 0x01040000, kNodeSection = 0x01041000,
                        kNodeCoordinates = 0x01041200, kDomainSection = 0x01042000,
                        kDomainHeader = 0x01042101, kElementType = 0x01042102, kDomainName = 0x01032105,
                        kElementList = 0x01042200, kSurfaceSection = 0x01043000, kSurfaceHeader = 0x01043101,
                        kSurfaceName = 0x01043104, kMostCorners = 0x01043105, kFaceList = 0x01043200,
                        kState = 0x02000000, kStateHeader = 0x02010000, kStateTime = 0x02010002,
                        kStateData = 0x02020000, kVariableNumber = 0x02020002, kVariableData = 0x02020003,
                        kNodeData = 0x02020300, kElementData = 0x02020400, kFaceData = 0x02020500;

/// Thrown inside this file only, when a chunk ends too early.
struct Damaged : std::runtime_error {
    using std::runtime_error::runtime_error;
};

template <class Number>
Number number_at(Bytes data, std::size_t place) {
    if (place + sizeof(Number) > data.size()) throw Damaged("a number is cut");
    Number value{};
    std::memcpy(&value, data.data() + place, sizeof value);
    return value;
}

std::vector<float> floats(Bytes data) {
    std::vector<float> values(data.size() / sizeof(float));
    std::memcpy(values.data(), data.data(), values.size() * sizeof(float));
    return values;
}

/// A text is stored with its length, or as a fixed box that zeros fill up.
std::string text_of(Bytes data) {
    std::string_view text(data.data(), data.size());
    if (data.size() >= 4 && number_at<std::uint32_t>(data, 0) == data.size() - 4) text.remove_prefix(4);
    return std::string(text.substr(0, text.find('\0')));
}

/// Calls action(number, content) for each chunk inside.
template <class Action>
void each_chunk(Bytes data, Action action) {
    for (std::size_t place = 0; place < data.size();) {
        const auto id = number_at<std::uint32_t>(data, place);
        const auto size = number_at<std::uint32_t>(data, place + 4);
        place += 8;
        if (size > data.size() - place) throw Damaged("a block is cut");
        action(id, data.subspan(place, size));
        place += size;
    }
}

std::vector<std::int32_t> corners_in(Bytes data, std::size_t from, std::size_t count) {
    std::vector<std::int32_t> corners(count);
    for (std::size_t i = 0; i < count; ++i) corners[i] = number_at<std::int32_t>(data, from + 4 * i);
    return corners;
}

class Reader {
  public:
    Xplt read(Bytes file) {
        if (file.size() < 4 || number_at<std::uint32_t>(file, 0) != kStart)
            throw Damaged("it is not a plot file");
        try {
            each_chunk(file.subspan(4), [&](std::uint32_t id, Bytes part) { top(id, part); });
        } catch (const Damaged&) {
            if (made_.moments.empty()) throw;  // else only the last moment is cut
        }
        return std::move(made_);
    }

  private:
    void top(std::uint32_t id, Bytes part) {
        if (id == kState) return moment(part);
        if (id == kMesh) return mesh(part);
        if (id != kRoot) return;
        each_chunk(part, [&](std::uint32_t inner, Bytes data) {
            if (inner == kHeader) header(data);
            if (inner == kDictionary) dictionary(data);
            if (inner == kMesh) mesh(data);
        });
    }

    static void header(Bytes data) {
        each_chunk(data, [](std::uint32_t id, Bytes value) {
            if (id == kCompression && number_at<std::uint32_t>(value, 0) != 0) throw Damaged("it is packed");
        });
    }

    void dictionary(Bytes data) {
        each_chunk(data, [&](std::uint32_t id, Bytes list) {
            if (id != kNodal && id != kDomain && id != kSurface) return;
            const auto where = id == kNodal    ? Xplt::Where::kPoints
                               : id == kDomain ? Xplt::Where::kDomains
                                               : Xplt::Where::kSurfaces;
            each_chunk(list, [&](std::uint32_t, Bytes item) { variable(where, item); });
        });
    }

    void variable(Xplt::Where where, Bytes item) {
        Xplt::Variable made;
        made.where = where;
        std::uint32_t type = 0, count = 0;
        each_chunk(item, [&](std::uint32_t id, Bytes value) {
            if (id == kItemType) type = number_at<std::uint32_t>(value, 0);
            if (id == kItemFormat)
                made.storage = static_cast<Xplt::Storage>(number_at<std::uint32_t>(value, 0));
            if (id == kItemCount) count = number_at<std::uint32_t>(value, 0);
            if (id == kItemName) made.name = text_of(value);
            if (id == kItemPart) made.parts.push_back(text_of(value));
        });
        constexpr std::array<std::size_t, 6> widths{1, 3, 6, 3, 21, 9};
        made.width = type < widths.size() ? widths[type] : type == 6 ? count : 3 * std::size_t{count};
        if (made.storage > Xplt::Storage::kRegion || made.width == 0) made.width = 0;  // it is left out later
        made_.variables.push_back(std::move(made));
    }

    void mesh(Bytes data) {
        each_chunk(data, [&](std::uint32_t id, Bytes section) {
            if (id == kNodeSection) {
                each_chunk(section, [&](std::uint32_t inner, Bytes value) {
                    if (inner == kNodeCoordinates) points(value);
                });
            } else if (id == kDomainSection) {
                each_chunk(section, [&](std::uint32_t, Bytes one) { domain(one); });
            } else if (id == kSurfaceSection) {
                each_chunk(section, [&](std::uint32_t, Bytes one) { surface(one); });
            }
        });
    }

    void points(Bytes value) {
        const auto all = floats(value);  // number, x, y, z
        for (std::size_t i = 0; i + 3 < all.size(); i += 4) {
            made_.points.push_back({all[i + 1], all[i + 2], all[i + 3]});
        }
    }

    void domain(Bytes data) {
        Xplt::Domain made;
        each_chunk(data, [&](std::uint32_t id, Bytes part) {
            if (id == kDomainHeader) {
                each_chunk(part, [&](std::uint32_t inner, Bytes value) {
                    if (inner == kElementType) made.type = number_at<std::int32_t>(value, 0);
                    if (inner == kDomainName) made.name = text_of(value);
                });
            } else if (id == kElementList) {
                each_chunk(part, [&](std::uint32_t, Bytes one) {
                    made.ids.push_back(number_at<std::int32_t>(one, 0));
                    made.elements.push_back(corners_in(one, 4, one.size() / 4 - 1));
                });
            }
        });
        made_.domains.push_back(std::move(made));
    }

    void surface(Bytes data) {
        Xplt::SurfaceFaces made;
        each_chunk(data, [&](std::uint32_t id, Bytes part) {
            if (id == kSurfaceHeader) {
                each_chunk(part, [&](std::uint32_t inner, Bytes value) {
                    if (inner == kSurfaceName) made.name = text_of(value);
                    if (inner == kMostCorners) made.corners = number_at<std::uint32_t>(value, 0);
                });
            } else if (id == kFaceList) {
                each_chunk(part, [&](std::uint32_t, Bytes face) {
                    made.faces.push_back(corners_in(face, 8, number_at<std::uint32_t>(face, 4)));
                });
            }
        });
        made_.surfaces.push_back(std::move(made));
    }

    void moment(Bytes data) {
        Xplt::Moment made;
        each_chunk(data, [&](std::uint32_t id, Bytes part) {
            if (id == kStateHeader) {
                each_chunk(part, [&](std::uint32_t inner, Bytes value) {
                    if (inner == kStateTime) made.time_s = number_at<float>(value, 0);
                });
            } else if (id == kStateData) {
                each_chunk(part, [&](std::uint32_t kind, Bytes list) { variables(kind, list, made); });
            }
        });
        made_.moments.push_back(std::move(made));
    }

    void variables(std::uint32_t kind, Bytes list, Xplt::Moment& moment) {
        const auto where = kind == kNodeData      ? std::optional(Xplt::Where::kPoints)
                           : kind == kElementData ? std::optional(Xplt::Where::kDomains)
                           : kind == kFaceData    ? std::optional(Xplt::Where::kSurfaces)
                                                  : std::nullopt;
        if (!where) return;
        each_chunk(list, [&](std::uint32_t, Bytes one) {
            std::size_t number = 0;
            each_chunk(one, [&](std::uint32_t id, Bytes value) {
                if (id == kVariableNumber) number = number_of(*where, number_at<std::uint32_t>(value, 0));
                if (id != kVariableData) return;
                each_chunk(value, [&](std::uint32_t region, Bytes numbers) {
                    moment.blocks.push_back({number, region == 0 ? 0 : region - 1, floats(numbers)});
                });
            });
        });
    }

    /// They are counted from 1 for each of the three kinds.
    [[nodiscard]] std::size_t number_of(Xplt::Where where, std::uint32_t count) const {
        for (std::size_t i = 0; i < made_.variables.size(); ++i) {
            if (made_.variables[i].where == where && --count == 0) return i;
        }
        throw Damaged("a variable is not in the list");
    }

    Xplt made_;
};

}  // namespace

Outcome<Xplt> read_xplt(const std::filesystem::path& path) {
    const auto damaged = [&](const std::string& why) {
        return Problem{"E-RESULT", std::format("{} is not complete: {}", path.string(), why), "Run it again"};
    };
    const auto file = files::read_all(path);
    if (!file) return damaged("it cannot be read");
    try {
        auto made = Reader().read(Bytes(file.value().data(), file.value().size()));
        if (made.moments.empty()) return damaged("it holds no moment");
        return made;
    } catch (const Damaged& error) {
        return damaged(error.what());
    }
}

}  // namespace matrix::febio
