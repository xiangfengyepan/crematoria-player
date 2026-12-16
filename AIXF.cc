#include "Player.hh"
#include <cmath>
#include <utility>
#include <algorithm>
#include <queue>
#include <list>

/**
 * Write the name of your player and save this file
 * with the same name and .cc extension.
 */
#define PLAYER_NAME Routefinder

struct PLAYER_NAME : public Player
{
    /**
     * Factory: returns a new instance of this class.
     * Do not modify this function.
     */
    static Player *factory()
    {
        return new PLAYER_NAME;
    }

    /**
     * Types and attributes for your player can be defined here.
     */

    typedef vector<int> VI;
    typedef vector<Pos> VP;

    struct findPos
    {
        Pos pos;
        int dist; // -1 if not find
    };

    struct outSide
    {
        findPos gem;
        findPos elevator;
        int rounds_left;
    };

    struct pickGem
    {
        findPos elevator_in;
        findPos gem;
        findPos elevator_out;
    };
    map<int, pickGem> gemPickers;

    struct Command
    {
        int id;
        Dir dir;
        int priority;

        bool operator<(const Command &rhs) const
        {
            return priority < rhs.priority;
        }
    };
    priority_queue<Command> command_queue;

    struct cellsDir
    {
        int ncells;
        Dir dir;

        bool operator<(const cellsDir &rhs) const
        {
            if (ncells != rhs.ncells)
                return ncells > rhs.ncells;
            return dir < rhs.dir;
        }
    };

    struct Path
    {
        int depth;
        findPos pos;

        bool operator<(const Path &rhs) const
        {
            if (depth != rhs.depth)
                return depth > rhs.depth;
            return pos.dist < rhs.pos.dist;
        }

        bool operator>(const Path &rhs) const
        {
            if (depth != rhs.depth)
                return depth > rhs.depth;
            return pos.dist > rhs.pos.dist;
        }
    };

    VP elevators;
    VP bad_ways;
    VI command_made;

    int sun_start = 40;
    int sun_end = sun_start + 39;

    bool units_next_to(const Pos &pos)
    {
        for (Dir dir = Bottom; dir <= LB; dir = Dir(dir + 1))
        {
            Pos next_pos = pos + dir;
            if (not empty_cell(next_pos))
                return true;
        }
        return false;
    }

    int cells_next_to(const Pos &pos)
    {
        int count = 0;
        for (Dir dir = Bottom; dir <= LB; dir = Dir(dir + 1))
        {
            Pos next_pos = pos + dir;
            if (is_valid_pos(next_pos))
                ++count;
        }
        return count;
    }

    bool is_bad_way(const Pos &pos, int ways)
    {
        return is_valid_pos(pos) and cells_next_to(pos) == ways;
    }

    bool bad_way_around(const Pos &pos, int ways)
    {
        for (Dir dir = Bottom; dir <= LB; dir = Dir(dir + 1))
        {
            if (is_bad_way(pos + dir, ways))
            {
                cerr << pos + dir << endl;
                return true;
            }
        }
        return false;
    }

    void search_on_board()
    {
        for (int i = 0; i < 40; ++i)
        {
            for (int j = 0; j < 80; ++j)
            {
                Pos pos(i, j, 0);
                if (is_valid_pos(pos))
                {
                    if (cell(pos).type == Elevator)
                        elevators.push_back(pos);
                    else if (is_bad_way(pos, 1))
                    {
                        cerr << "find one way: " << pos << endl;
                        bad_ways.push_back(pos);
                    }
                    else if (is_bad_way(pos, 2))
                    {
                        if (bad_way_around(pos, 1))
                        {
                            cerr << "find one two way" << pos << endl;
                            bad_ways.push_back(pos);
                        }
                        // else cerr << "find two way: " << pos << endl;
                    }
                }
            }
        }
    }

    int search_on_area(const Pos &a, const Pos &b)
    {
        Pos TopLeftCorner, BottomRightCorner;
        TopLeftCorner.i = min(a.i, b.i);
        TopLeftCorner.j = min(a.j, b.j);
        BottomRightCorner.i = max(a.i, b.i);
        BottomRightCorner.j = max(a.j, b.j);

        int count = 0;
        for (int i = TopLeftCorner.i; i <= BottomRightCorner.i; ++i)
        {
            for (int j = TopLeftCorner.j; j <= BottomRightCorner.j; ++j)
            {
                if (is_valid_pos(Pos(i, j, 0)) and cell(Pos(i, j, 0)).owner != me())
                    ++count;
            }
        }
        return count;
    }

    Pos steps(const Pos &pos, const Dir &dir, int steps)
    {
        Pos new_pos = pos;
        for (int i = 0; i < steps; ++i)
            new_pos += dir;
        return new_pos;
    }

    int search_on_area(const Pos &a, const Dir &dir, int depth)
    {
        Pos b = steps(a, dir, depth);
        return search_on_area(a, b);
    }

    bool is_in_list(const list<cellsDir> &list, const Dir &dir)
    {
        for (cellsDir i : list)
        {
            if (i.dir == dir)
                return true;
        }
        return false;
    }

    void fillListDir(list<cellsDir> &list)
    {
        auto it = list.begin();
        Dir actual_dir = (*it).dir;
        ++it;

        actual_dir = (*it).dir;
        ++it;
        while (it != list.end() and list.size() < 8)
        {
            if (not is_in_list(list, Dir((actual_dir + 1) % 8)))
                list.insert(it, {0, Dir((actual_dir + 1) % 8)});
            if (not is_in_list(list, Dir((actual_dir - 1) % 8)))
                list.insert(it, {0, Dir((actual_dir - 1) % 8)});
            actual_dir = (*it).dir;
            ++it;
        }
    }

    list<cellsDir> getCellDirections(const Pos &pos, int depth)
    {
        vector<cellsDir> v;
        for (Dir dir = Dir(1); dir < Dir(8); dir = Dir(dir + 2))
            v.push_back({search_on_area(pos, dir, depth), dir});
        sort(v.begin(), v.end());

        std::list<cellsDir> list;
        for (auto i : v)
            list.push_back(i);

        fillListDir(list);
        return list;
    }

    // my_unit en a busca en area a->b enemy_type
    findPos search_on_area(const Pos &a, const Pos &b, const UnitType &enemy_type)
    {
        Pos TopLeftCorner, BottomRightCorner;
        TopLeftCorner.i = min(a.i, b.i);
        TopLeftCorner.j = min(a.j, b.j);
        BottomRightCorner.i = max(a.i, b.i);
        BottomRightCorner.j = max(a.j, b.j);

        for (int i = TopLeftCorner.i; i <= BottomRightCorner.i; ++i)
        {
            for (int j = TopLeftCorner.j; j <= BottomRightCorner.j; ++j)
            {
                if (not empty_cell(Pos(i, j, a.k)) and unit(cell(i, j, a.k).id).type == enemy_type)
                {
                    cerr << "debug" << Pos(i, j, a.k) << " " << distance(a, Pos(i, j, a.k)) << endl;
                    return {Pos(i, j, a.k), distance(a, Pos(i, j, a.k))};
                }
            }
        }
        return {Pos(), -1};
    }

    void send_command(int id, const Dir &dir, int priority)
    {
        command_queue.push({id, dir, priority});
    }

    void send_command(int id, const Dir &dir)
    {
        send_command(id, dir, 0);
    }

    bool find(const findPos &target)
    {
        return target.dist != -1;
    }

    bool empty_cell(const Pos &pos)
    {
        return cell(pos).id == -1;
    }

    bool is_in_vector(const VP &v, const Pos &pos)
    {
        for (Pos i : v)
        {
            if (i == pos)
            {
                // cerr << "in commnad made in pos: " << pos << endl;
                return true;
            }
        }
        return false;
    }

    bool is_in_vector(const VI &v, int id)
    {
        for (int i : v)
        {
            if (i == id)
            {
                // cerr << "in commnad made for unit: " << id << endl;
                return true;
            }
        }
        return false;
    }

    bool is_valid_pos(const Pos &pos)
    {
        return pos_ok(pos) and cell(pos).type != Rock;
    }

    // dependiendo del type es valido ir a pos
    bool is_valid_pos(const Pos &pos, const UnitType &type)
    {
        if (type == Furyan)
            return is_valid_pos(pos) and (empty_cell(pos) or unit(cell(pos).id).player != me());
        // si son Pioneers
        return is_valid_pos(pos) and empty_cell(pos);
    }

    bool is_valid_move(const Unit &my_unit, const Dir &dir)
    {
        Pos next_pos = my_unit.pos + dir;
        return is_valid_pos(next_pos, my_unit.type); // and not is_in_vector(command_made, next_pos);
    }

    int distance(const Pos &a, const Pos &b)
    {
        return max(abs(b.i - a.i), abs(b.j - a.j));
    }

    int min_distance(const Pos &a, const Pos &b)
    {
        const Pos new_a = Pos(a.i, a.j + 80, a.k);
        const Pos new_b = Pos(b.i, b.j + 80, b.k);
        return min(distance(a, b), min(distance(new_a, b), distance(new_b, a)));
    }

    Dir get_dir(const Pos &a, const Pos &b)
    {
        if (a.i < b.i) // si el desti esta a baix
        {
            if (a.j == b.j)
                return Bottom;
            return (a.j < b.j) ? BR : LB;
        }
        else if (a.i > b.i) // si desti esta a d'alt
        {
            if (a.j == b.j)
                return Top;
            return (a.j < b.j) ? RT : TL;
        }
        return (a.j < b.j) ? Right : Left;
    }

    Dir opposit_dir(const Dir &dir)
    {
        return Dir((dir + 4) % 8);
    }

    Dir get_valid_dir(const Unit &my_unit, const Pos &target_pos, bool escape)
    {
        Dir dir = get_dir(my_unit.pos, target_pos);
        if (escape)
            dir = opposit_dir(dir);

        if (is_valid_move(my_unit, dir))
            return dir;

        for (int i = 1; i <= 3; ++i)
        {
            // tria el millor entre dir1 i dir2
            Dir dir1 = Dir((dir + i) % 8);
            Dir dir2 = Dir((dir - i + 8) % 8);
            if (is_valid_move(my_unit, dir1) and is_valid_move(my_unit, dir2))
            {

                int dist1 = min_distance(my_unit.pos + dir1, target_pos);
                int dist2 = min_distance(my_unit.pos + dir2, target_pos);
                if (escape)
                    return dist1 > dist2 ? dir1 : dir2;
                else
                    return dist1 < dist2 ? dir1 : dir2;
            }
            else if (is_valid_move(my_unit, dir1))
                return dir1;
            else if (is_valid_move(my_unit, dir2))
                return dir2;
        }
        return opposit_dir(dir);
    }

    Dir escape(const Unit &my_unit, const Pos &enemy_pos)
    {
        if (round() >= 118) // no fa falta escapar
            debug_msg("no fa falta escapar");

        return BFS_Path<less<Path>>(my_unit.pos, 1, enemy_pos, false);
    }

    Dir moveTo(const Unit &my_unit, const Pos &target)
    {
        //return BFS_Path<greater<Path>>(my_unit.pos, 1, target, true);
        return get_valid_dir(my_unit, target, false);
    }

    // encuentra target en la misma altura
    // calcula distancia i pos del target
    findPos BFS_Unit(const Pos &my_unit_pos, const UnitType &target, int depth, bool is_enemy)
    {
        vector<vector<bool>> visited(40, vector<bool>(80, false));
        queue<findPos> q;
        q.push({my_unit_pos, 0});
        visited[my_unit_pos.i][my_unit_pos.j] = true;

        while (not q.empty())
        {
            Pos actual_pos = q.front().pos;
            int dist = q.front().dist;
            q.pop();

            if (dist < depth)
            {
                vector<Dir> directions = {Bottom, BR, Right, RT, Top, TL, Left, LB};
                if (my_unit_pos.i >= 20)
                    directions = {Right, Left, RT, TL, BR, LB, Top, Down};
                else
                    directions = {Right, Left, BR, LB, RT, TL, Down, Top};

                for (Dir dir : directions)
                // for (Dir dir = Bottom; dir <= LB; dir = Dir(dir + 1))
                {
                    // Dir dir = Dir(i);
                    Pos next_pos = actual_pos + dir;
                    if (is_valid_pos(next_pos) and not visited[next_pos.i][next_pos.j])
                    {
                        if (not empty_cell(next_pos))
                        {
                            Unit u = unit(cell(next_pos).id);
                            if (u.type == target and u.player != me() and is_enemy)
                                return {next_pos, dist + 1};
                            else if (u.type == target and u.player == me() and not is_enemy)
                                return {next_pos, dist + 1};
                        }

                        visited[next_pos.i][next_pos.j] = true;
                        q.push({next_pos, dist + 1});
                    }
                }
            }
        }
        return {Pos(), -1};
    }

    // encuentra cell en la misma altura
    // calcula distancia i pos del cell
    findPos BFS_Cell(const Unit &my_unit, const CellType &target, int depth)
    {
        vector<vector<bool>> visited(40, vector<bool>(80, false));
        queue<findPos> q;
        q.push({my_unit.pos, 0});
        visited[my_unit.pos.i][my_unit.pos.j] = true;
        findPos no_owner_cell = {Pos(), -1};

        while (not q.empty())
        {
            Pos actual_pos = q.front().pos;
            int dist = q.front().dist;
            q.pop();

            if (dist < depth)
            {
                vector<Dir> directions = {Bottom, BR, Right, RT, Top, TL, Left, LB};
                if (my_unit.pos.i >= 20)
                    directions = {Right, Left, RT, TL, BR, LB, Top, Down};
                else
                    directions = {Right, Left, BR, LB, RT, TL, Down, Top};
                // vector<Dir> directions;
                // list<cellsDir> l = getCellDirections(my_unit.pos, 9); // 4(9/2), 9, 10
                // for (auto i : l)
                //     directions.push_back(i.dir);

                for (Dir dir : directions)
                {
                    // Dir dir = Dir(i);
                    Pos next_pos = actual_pos + dir;
                    if (is_valid_pos(next_pos) and not visited[next_pos.i][next_pos.j])
                    {
                        Cell c = cell(next_pos);
                        if (c.owner != me() and c.type == target and c.owner != -1)
                            return {next_pos, dist + 1};
                        else if (not find(no_owner_cell) and c.owner != me() and c.type == target)
                            no_owner_cell = {next_pos, dist + 1};

                        visited[next_pos.i][next_pos.j] = true;
                        q.push({next_pos, dist + 1});
                    }
                }
                if (find(no_owner_cell))
                {
                    debug_msg("find no owner cell");
                    return no_owner_cell;
                }
            }
        }
        return {Pos(), -1};
    }


    template <typename F>
    Dir BFS_Path(const Pos &iniPos, int depth, const Pos &target_pos, bool chase)
    {
        vector<vector<Dir>> visited(40, vector<Dir>(80, None));

        priority_queue<Path, vector<Path>, F> pq_enemy;
        pq_enemy.push({0, {iniPos, min_distance(iniPos, target_pos)}});

        visited[iniPos.i][iniPos.j] = Right;
        while (not pq_enemy.empty())
        {
            Path path = pq_enemy.top();
            if (not chase and depth < path.depth)
                break;

            pq_enemy.pop();
            
            vector<Dir> directions = {Bottom, BR, Right, RT, Top, TL, Left, LB};
            for (Dir dir : directions)
            {
                Pos next_pos = path.pos.pos + dir;
                if (is_valid_pos(next_pos) and visited[next_pos.i][next_pos.j] == None)
                {
                    visited[next_pos.i][next_pos.j] = dir;
                    pq_enemy.push({path.depth + 1, {next_pos, min_distance(next_pos, target_pos)}});
                }
            }
        }

        Pos actual_pos = pq_enemy.top().pos.pos;
        Dir dir = None;
        while (actual_pos != iniPos)
        {
            dir = visited[actual_pos.i][actual_pos.j];
            actual_pos += opposit_dir(dir);
        }
        return dir;
    }

    bool escape_from_unit(const Unit &my_unit, const UnitType &enemy_type, int min_dist)
    {
        findPos enemy = BFS_Unit(my_unit.pos, enemy_type, min_dist, true);

        if (find(enemy) and enemy.dist <= min_dist)
        {
            Dir dir = escape(my_unit, enemy.pos);
            send_command(my_unit.id, dir);
            return true;
        }
        return false;
    }

    // outside
    bool no_sun(const Pos &pos)
    {
        return (pos.j < sun_start and pos.j > sun_end);
    }

    VP gems_loc()
    {
        VP v;
        for (int i = 0; i < 40; ++i)
        {
            for (int j = sun_end + 1; j < sun_start; ++j)
            {
                if (no_sun(Pos(i, j, 1)) and cell(i, j, 1).gem)
                    v.push_back(Pos(i, j, 1));
            }
        }
        return v;
    }

    findPos find_elevator(const Pos &pos)
    {
        findPos near_elevator = {Pos(), 80};
        for (Pos elevator_pos : elevators)
        {
            int dist = distance(pos, elevator_pos);
            if (dist < near_elevator.dist)
                near_elevator = {elevator_pos, dist};
        }
        return near_elevator; // sempre trobara elevator
    }

    pair<findPos, findPos> near_gem_elevator(const Pos &pos)
    {
        VP gems = gems_loc();

        int min_dist = 80; // maxima distancia es 80
        findPos near_gem;
        findPos near_elevator;
        for (Pos gem_pos : gems)
        {
            int dist_go = distance(pos, gem_pos);
            findPos elevator = find_elevator(gem_pos);
            if (dist_go + elevator.dist < min_dist)
            {
                near_gem = {gem_pos, dist_go};
                near_elevator = elevator;
                min_dist = dist_go + elevator.dist;
            }
        }
        if (min_dist == 80)
            return {{Pos(), -1}, {Pos(), -1}};
        return {near_gem, near_elevator}; // retorna la gema amb distancia per agafar i per baixar
    }

    outSide pick_gem(const Pos &pos)
    {
        if (not no_sun(pos))
            return {{Pos(), -1}, {Pos(), -1}, -1};

        pair<findPos, findPos> aux = near_gem_elevator(pos);
        findPos gem = aux.first;
        findPos elevator_out = aux.second;
        if (find(gem))
        {
            int sun_dist = (elevator_out.pos.j - sun_end) / 2;
            if ((elevator_out.pos.j - sun_end) % 2 != 0) // round up
                ++sun_dist;

            int dist = gem.dist + elevator_out.dist + 2; // get up and get down

            if (120 - round() - dist < 0) // distance to only pick the gem
                dist = gem.dist + 1;
            int rounds_left = sun_dist - dist - 1;

            if (dist < sun_dist) // and not find(search_on_area(pos, gem.pos, Necromonger)) and not find(search_on_area(gem.pos, elevator_out.pos, Necromonger)))
                return {gem, elevator_out, rounds_left};
        }
        return {{Pos(), -1}, {Pos(), -1}, -1};
    }

    bool repitedGemPicker(const Pos &gem_pos)
    {
        for (auto it = gemPickers.begin(); it != gemPickers.end(); ++it)
        {
            if (it->second.gem.pos == gem_pos) // si ya hay una que va a por la gema
                return true;
        }
        return false;
    }

    void makeGemPickers()
    {
        for (Pos elevator_in : elevators)
        {
            outSide gem_elevator = pick_gem(elevator_in);

            findPos gem = gem_elevator.gem;
            if (not find(gem) or repitedGemPicker(gem.pos)) // si no hay gema o ya hay una que la busca
                continue;

            findPos nearest_pioneer = BFS_Unit(elevator_in, Pioneer, gem_elevator.rounds_left, false);
            if (not find(nearest_pioneer) or 120 - round() < nearest_pioneer.dist + gem.dist + 1)
                continue;

            findPos elevator_out = gem_elevator.elevator;
            gemPickers[cell(nearest_pioneer.pos).id] = {{elevator_in, nearest_pioneer.dist}, gem, elevator_out};
            cerr << "pick" << endl;
            debug_pick_gem(elevator_in, gem, elevator_out, nearest_pioneer);
        }
    }
    // outside

    void move_pioneers()
    {
        int hellhounds_dist = pioneers(me()).size() > 16 ? 4 : 5; // [4..5]
        const int furyans_dist = 4;                               // [4]
        const int depth_for_cave = 9;                             // [8..10]
        vector<int> P = pioneers(me());
        for (int id : P)
        {
            if (unit(id).pos.k == 1) // and gemPickers.find(id) != gemPickers.end()) // minions en outside
            {
                findPos gem = gemPickers.at(id).gem;

                if (unit(id).pos != gem.pos and cell(gem.pos).gem) // ir gem si sigue habiendo
                {
                    debug_msg("going gem");
                    Dir dir = moveTo(unit(id), gem.pos);
                    send_command(id, dir);
                }
                else // ir elevator-out
                {
                    // mira si hi ha un altra gema
                    outSide gem_elevator = pick_gem(unit(id).pos);
                    if (gem_elevator.rounds_left >= 0)
                    {
                        debug_msg("going other gem");
                        gemPickers[id] = {findPos(), gem_elevator.gem, gem_elevator.elevator};

                        Dir dir = moveTo(unit(id), gem_elevator.gem.pos);
                        send_command(id, dir);

                        debug_findPos(gem_elevator.gem);
                        debug_findPos(gem_elevator.elevator);
                    }
                    else
                    {
                        debug_msg("going elevator_out");
                        findPos elevator_out = gemPickers.at(id).elevator_out;
                        // if (unit(id).pos != elevator_out.pos)
                        if (unit(id).pos != elevator_out.pos + Up)
                        {
                            Dir dir = moveTo(unit(id), elevator_out.pos);
                            send_command(id, dir);
                        }
                        else
                        {
                            debug_msg("going down");
                            // if (empty_cell(unit(id).pos + Down))
                            //     gemPickers.erase(id);
                            send_command(id, Down); // bajar del elevator
                        }
                    }
                }
            }
            else if (unit(id).pos.k == 0) // minions en cave
            {
                if (escape_from_unit(unit(id), Hellhound, hellhounds_dist))
                {
                    if (gemPickers.find(id) != gemPickers.end())
                        gemPickers.erase(id);
                    continue;
                }

                if (gemPickers.find(id) != gemPickers.end() and not cell(gemPickers.at(id).gem.pos).gem)
                    gemPickers.erase(id);

                else if (gemPickers.find(id) != gemPickers.end()) // si es un gemPicker i sigue habiendo una gema
                {
                    debug_msg("going elevator_in");
                    findPos elevator_in = gemPickers.at(id).elevator_in;

                    if (unit(id).pos != elevator_in.pos) // ir a elevator-in
                    {
                        Dir dir = moveTo(unit(id), elevator_in.pos);
                        send_command(id, dir);
                        continue;
                    }
                    else // subir
                    {
                        if (find(search_on_area(unit(id).pos + Up, gemPickers.at(id).gem.pos, Necromonger)))
                        {
                            debug_msg("find Necromonger");
                            gemPickers.erase(id);
                        }
                        else
                        {
                            debug_msg("going outside");
                            send_command(id, Up);
                            continue;
                        }
                    }
                }

                if (escape_from_unit(unit(id), Furyan, furyans_dist))
                    continue;

                if (escape_from_unit(unit(id), Hellhound, hellhounds_dist + 2))
                    continue;

                findPos target_cave = BFS_Cell(unit(id), Cave, depth_for_cave);
                if (find(target_cave))
                {
                    Dir dir = moveTo(unit(id), target_cave.pos);
                    send_command(id, dir); // move to nearest no own cave
                    continue;
                }

                findPos elevator_pos = BFS_Cell(unit(id), Elevator, 3);
                if (find(elevator_pos))
                {
                    Dir dir = moveTo(unit(id), elevator_pos.pos);
                    send_command(id, dir);
                    continue;
                }

                debug_msg("no trobat cell");
                Dir dir = Dir(random(0, 7));
                dir = moveTo(unit(id), unit(id).pos + dir);
                send_command(id, dir);
            }
        }
    }

    void move_furyans()
    {
        int hellhounds_dist = furyans(me()).size() > 5 ? 5 : 6; // [5..6]
        const int depth = 4;
        const int depth_elevator = 3; //[0,3,4]

        const int depth_for_furyans = 4;
        const int depth_for_pioneers = 4;

        vector<int> F = furyans(me());
        for (int id : F)
        {
            if (unit(id).pos.k == 0) // warrior en cave
            {
                if (escape_from_unit(unit(id), Hellhound, hellhounds_dist))
                    continue;

                findPos target_pioneer = BFS_Unit(unit(id).pos, Pioneer, depth, true);
                if (find(target_pioneer))
                {
                    Dir dir = moveTo(unit(id), target_pioneer.pos);
                    send_command(id, dir); // move to nearest Pioneer
                    continue;
                }

                findPos target_furyan = BFS_Unit(unit(id).pos, Furyan, depth, true);
                if (find(target_furyan))
                {
                    bool fight = unit(id).health > unit(cell(target_furyan.pos).id).health - 20;
                    if (fight)
                    {
                        Dir dir = moveTo(unit(id), target_furyan.pos);
                        send_command(id, dir);
                        continue;
                    }
                    else if (target_furyan.dist <= 4)
                    {
                        debug_unit(id, "my_unit");
                        debug_unit(cell(target_furyan.pos).id, "enemy");
                        cerr << "furyan escape " << endl;
                        Dir dir = escape(unit(id), target_furyan.pos);
                        send_command(id, dir); // escape
                        continue;
                    }
                }

                // cerr << "furyan: no trobat" << endl;

                findPos elevator_pos = BFS_Cell(unit(id), Elevator, depth_elevator);
                if (find(elevator_pos))
                {
                    Dir dir = moveTo(unit(id), elevator_pos.pos);
                    send_command(id, dir);
                    continue;
                }

                cerr << "furyan: no trobat" << endl;
                Dir dir = Dir(random(0, 7));
                dir = moveTo(unit(id), unit(id).pos + dir);
                send_command(id, dir);
            }
        }
    }

    void give_command_with_priorities()
    {
        while (not command_queue.empty())
        {
            Command c = command_queue.top();
            if (not is_in_vector(command_made, c.id))
                command(c.id, c.dir);
            command_made.push_back(c.id);
            command_queue.pop();
        }
        if (command_queue.size() != 0)
            cerr << "error: commnad queue" << endl;
        command_made = VI(); // reiniciar cada ronda
    }

    void priority_move()
    {
        for (int id : furyans(me()))
        {
            findPos target_hellhound = BFS_Unit(unit(id).pos, Hellhound, 2, true);
            if (find(target_hellhound))
            {
                Dir dir = escape(unit(id), target_hellhound.pos);
                if (units_next_to(unit(id).pos + dir))
                {
                    debug_msg("priority: furyan escape hellhound");
                    send_command(id, dir, -14);
                    continue;
                }
            }
            findPos target_furyan = BFS_Unit(unit(id).pos, Furyan, 1, true);
            if (find(target_furyan))
            {
                bool fight = unit(id).health > unit(cell(target_furyan.pos).id).health - 20;
                if (fight)
                {
                    debug_msg("priority: furyan atack furyan");

                    Dir dir = moveTo(unit(id), target_furyan.pos);
                    send_command(id, dir, -8);
                }
                else
                {
                    debug_msg("priority: furyan escape furyan");
                    debug_unit(id, "my_unit");
                    debug_unit(cell(target_furyan.pos).id, "enemy");
                    debug_msg("furyan escape");

                    Dir dir = escape(unit(id), target_furyan.pos);
                    send_command(id, dir, (unit(id).health <= 20 ? -15 : -8));
                    continue;
                }
            }
            findPos target_pioneer = BFS_Unit(unit(id).pos, Pioneer, 1, true);
            if (find(target_pioneer))
            {
                if (unit(cell(target_pioneer.pos).id).health <= 20)
                {
                    debug_msg("priority: furyan atack pioneer low");
                    Dir dir = moveTo(unit(id), target_pioneer.pos);
                    send_command(id, dir, -7);
                    continue;
                }
                debug_msg("priority: furyan atack pioneer");
                Dir dir = moveTo(unit(id), target_pioneer.pos);
                send_command(id, dir, -5);
            }
        }

        for (int id : pioneers(me()))
        {
            if (gemPickers.find(id) != gemPickers.end() and gemPickers.at(id).gem.dist == 1 and find(BFS_Unit(gemPickers.at(id).gem.pos, Pioneer, 1, true)))
            {
                debug_msg("priority: pioneer get gem");
                Dir dir = moveTo(unit(id), gemPickers.at(id).gem.pos);
                send_command(id, dir, -100);
                continue;
            }
            if (sun_end >= unit(id).pos.j - 2 and gemPickers.find(id) != gemPickers.end() and unit(id).pos == gemPickers.at(id).elevator_out.pos + Up and not cell(gemPickers.at(id).gem.pos).gem and (find(BFS_Unit(unit(id).pos + Down, Pioneer, 1, true)) or find(BFS_Unit(unit(id).pos + Down, Pioneer, 1, false))))
            {
                debug_msg("priority: pioneer go down");
                send_command(id, Down, -10);
                continue;
            }
            findPos target_hellhound = BFS_Unit(unit(id).pos, Hellhound, 2, true);
            if (find(target_hellhound))
            {
                Dir dir = escape(unit(id), target_hellhound.pos);
                if (units_next_to(unit(id).pos + dir))
                {
                    debug_msg("priority: pioneer escape hellhound");
                    send_command(id, dir, -9);
                    continue;
                }
            }
            findPos target_furyan = BFS_Unit(unit(id).pos, Furyan, 1, true);
            if (find(target_furyan))
            {

                if (unit(id).health <= 20)
                {
                    debug_msg("priority pioneer low escape furyan");
                    Dir dir = escape(unit(id), target_furyan.pos);
                    send_command(id, dir, -6);
                    continue;
                }
                debug_msg("priority pioneer escape furyan");
                Dir dir = escape(unit(id), target_furyan.pos);
                send_command(id, dir, -4);
                continue;
            }
        }
    }

    // debug
    void debug_unit(int id, const string &msg, int start, int end)
    {
        if (round() >= start and round() <= end)
        {
            Unit my_unit = unit(id);
            cerr << msg << endl;
            cerr << "pos: " << my_unit.pos << endl;
            cerr << "health: " << my_unit.health << endl;
        }
    }

    void debug_findPos(const findPos &findPos)
    {
        cerr << "debug: " << findPos.pos << " " << findPos.dist << endl;
    }

    void debug_pick_gem(const Pos &elevator_in, const findPos &gem, const findPos &elevator_out, const findPos &nearest_pioneer)
    {
        // cerr << "pick gem in: " << elevator_in << endl;
        // cerr << "pioneer: ";
        debug_findPos(nearest_pioneer);
        debug_findPos(gem);
        debug_findPos(elevator_out);
    }

    void debug_unit(int id, const string &msg)
    {
        debug_unit(id, msg, 0, 120);
    }

    void debug_msg(const string &msg)
    {
        cerr << "debug: " << msg << endl;
    }

    int npioneers = 15;
    int nfuryans = 5;
    void debug_kills_death()
    {
        if (int(pioneers(me()).size()) < npioneers)
            debug_msg("mort pioneer");
        else if (int(pioneers(me()).size()) > npioneers)
            debug_msg("kill pioneer");
        if (int(furyans(me()).size()) < nfuryans)
            debug_msg("mort furyan");
        else if (int(furyans(me()).size()) > nfuryans)
            debug_msg("kill furyan");

        npioneers = int(pioneers(me()).size());
        nfuryans = int(furyans(me()).size());
    }
    // debug

    /**
     * Play method, invoked once per each round.
     */
    virtual void play()
    {
        if (round() == 0)
            search_on_board();

        makeGemPickers();
        move_furyans();
        move_pioneers();

        priority_move();

        give_command_with_priorities();

        // debug
        debug_kills_death();
        // actulaizar sun
        sun_start = (sun_start + 2) % 80;
        sun_end = (sun_start + 39) % 80;
    }
};

/**
 * Do not modify the following line.
 */
RegisterPlayer(PLAYER_NAME);