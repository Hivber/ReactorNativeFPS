#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace reactor::building_v2 {

constexpr std::uint32_t kSaveMagic = 0x42574432u;
constexpr std::uint16_t kSaveVersion = 1;
constexpr float kGridUnit = 3.0f;

enum class PieceKind : std::uint8_t {
    Foundation=0, Floor=1, Wall=2, DoorFrame=3, WindowFrame=4,
    Pillar=5, Stair=6, Roof=7
};
enum class Material : std::uint8_t { Thatch=0, Wood=1, Stone=2, Metal=3, Armored=4, Titanium=5 };
enum class RejectReason : std::uint8_t {
    None=0, InvalidInput, DuplicateId, MissingSupport, OccupiedSocket,
    Collision, Unsupported, InvalidMaterial, AtMaxHealth, NotDamaged
};
enum class DamageKind : std::uint8_t { Melee=0, Firearm=1, Explosive=2, Decay=3 };

struct Transform {
    float x=0, y=0, z=0, yaw=0;
};
struct PieceDefinition {
    float length, width, height;
    float maxSlopeDegrees;
    std::uint8_t supportClass;
};
struct Piece {
    std::uint32_t id=0;
    PieceKind kind=PieceKind::Foundation;
    Material material=Material::Wood;
    Transform transform{};
    float health=0, maxHealth=0;
    std::uint32_t ownerId=0;
    std::array<std::uint32_t,8> supports{};
    std::uint8_t supportCount=0;
    bool authorized=true;
};
struct OperationResult {
    RejectReason reason=RejectReason::None;
    std::uint32_t pieceId=0;
    explicit operator bool() const { return reason==RejectReason::None; }
};
struct DamageResult {
    OperationResult operation{};
    float applied=0;
    bool destroyed=false;
};

const PieceDefinition& definition(PieceKind kind);
float maximumHealth(Material material);
bool validMaterial(Material material);
bool validTransform(const Transform& transform);
bool validPieceKind(PieceKind kind);

class BuildingWorld {
public:
    OperationResult place(const Piece& piece);
    OperationResult remove(std::uint32_t pieceId, bool cascadeUnsupported=false);
    OperationResult upgrade(std::uint32_t pieceId, Material material, std::uint32_t actorId);
    OperationResult repair(std::uint32_t pieceId, float amount, std::uint32_t actorId);
    DamageResult damage(std::uint32_t pieceId, DamageKind kind, float amount);
    const Piece* find(std::uint32_t pieceId) const;
    const std::vector<Piece>& pieces() const { return pieces_; }
    void clear();
    bool validate(std::string* error=nullptr) const;
    std::vector<std::uint8_t> serialize() const;
    bool deserialize(const std::uint8_t* data, std::size_t size, std::string* error=nullptr);
private:
    bool hasSupport(const Piece& piece) const;
    bool overlaps(const Piece& candidate) const;
    void rebuildSupportLinks();
    std::vector<std::uint32_t> unsupportedAfterRemoving(std::uint32_t id) const;
    std::vector<Piece> pieces_;
};

} // namespace reactor::building_v2
