#pragma once

#include "main.h"

const int PathLimit = 160;
const int QueueSize = 8192;
const int MaxTileSearchType = 6;

enum TSType {
    TS_TRIAD_LAND = 0,
    TS_TRIAD_SEA = 1,
    TS_TRIAD_AIR = 2,
    TS_SEA_AND_SHORE = 3,
    TS_TERRITORY_LAND = 4,
    TS_TERRITORY_SHORE = 5,
    TS_TERRITORY_PACT = 6,
};

enum NodesetType {
    NODE_BOREHOLE, // Borehole being built
    NODE_RAISE_LAND, // Land raise action initiated
    NODE_SENSOR_ARRAY, // Sensor being built
    NODE_NEED_FERRY,
    NODE_BASE_SITE, // Skip from search
    NODE_CONVOY_SITE, // Skip from search
    NODE_GOAL_RAISE_LAND, // Former priority only
    NODE_NAVAL_START,
    NODE_NAVAL_BEACH,
    NODE_NAVAL_END,
    NODE_NAVAL_PICK,
    NODE_SCOUT_SITE,
    NODE_PATROL, // Includes probes/transports
    NODE_COMBAT_PATROL, // Only attack-capable units
};

struct PathNode {
    int x;
    int y;
    int dist;
    int prev;
};

class TileSearch {
    int type;
    int head;
    int tail;
    MAP* sq;
    void reset();
    void add_start(int x, int y);
    public:
    int rx, ry, dist, current, faction_id, y_skip;
    PathNode paths[QueueSize];
    Points oldtiles;
    void init(int x, int y, int ts_type);
    void init(int x, int y, int ts_type, int ts_skip);
    void init(const PointList& points, TSType ts_type, int ts_skip);
    void get_route(PointList& pp);
    void adjust_roads(PMTable& tbl, int value);
    void connect_roads(PMTable& tbl, int x, int y, int plr_id);
    bool has_zoc(int plr_id);
    PathNode& get_prev();
    PathNode& get_node();
    MAP* get_next();
};

int path_get_next(int x1, int y1, int x2, int y2, int unit_id, int faction_id);
int show_path_cost(int x1, int y1, int x2, int y2, int unit_id, int faction_id);
int path_cost(int x1, int y1, int x2, int y2, int unit_id, int faction_id, int max_cost);
int route_dist(PMTable& tbl, int x1, int y1, int x2, int y2);
void update_move_path(PMTable& tbl, int veh_id, int tx, int ty);
std::vector<MapTile> iterate_tiles(int x, int y, size_t start_index, size_t end_index);
int nearby_items(int x, int y, size_t start_index, size_t end_index, uint32_t item);
bool defend_tile(VEH* veh, MAP* sq);
bool safe_path(TileSearch& ts, int faction_id, bool skip_owner);
bool has_base_sites(TileSearch& ts, int x, int y, int faction_id, int triad);
int defender_goal(int x, int y, int faction_id, int triad);
int defender_count(int x, int y, int veh_skip_id);
int garrison_count(int x, int y);
int veh_cargo_loaded(int veh_id);
int cargo_capacity(int x, int y, int faction_id);
bool has_transport(int x, int y, int faction_id);
int move_to_base(int veh_id, bool ally);
int escape_move(int veh_id);
int search_escape(TileSearch& ts, int veh_id, int* tx, int* ty);
int search_base(TileSearch& ts, int veh_id, bool ally, int* tx, int* ty);
int search_route(TileSearch& ts, int veh_id, int* tx, int* ty);

