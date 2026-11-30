#ifndef ONLAB_SNAKE_ENGINE_H
#define ONLAB_SNAKE_ENGINE_H

#include "fullerene_engine.h"
#include <vector>
#include <map>
#include <set>
#include <iostream>
#include <algorithm>
#include <fstream>
#include <string>
#include <ctime>

enum class Player { None, Player1, Player2 };
enum class GamePhase { Placement, Movement, GameOver }; //allapotok
enum class Winner { None, Player1, Player2, Tie };

struct Snake {
    int id;
    Player owner;
    std::vector<int> tiles;

    // Az osszes lehetseges "kepzeletbeli fonal" (Hamilton-ut) ami bejarja a kigyot
    std::vector<std::vector<int>> validPaths;

    bool touchesPentagon;
    bool isAnomaly = false;

    int getLength() const {
        return tiles.size();
    }

    // Rekurziv melysegi kereses (DFS) a fonal vegigvezetesere
    void findPathsDFS(int current, std::vector<int>& currentPath, const FullereneGrid& grid) {
        if (currentPath.size() == tiles.size()) {
            validPaths.push_back(currentPath);
            return;
        }

        const Tile& t = grid.getTile(current);
        for (int neighbor : t.edgeNeighbors) {
            if (neighbor != -1 &&
                std::find(tiles.begin(), tiles.end(), neighbor) != tiles.end() &&
                std::find(currentPath.begin(), currentPath.end(), neighbor) == currentPath.end()) {

                currentPath.push_back(neighbor);
                findPathsDFS(neighbor, currentPath, grid);
                currentPath.pop_back(); // Visszalepes (backtracking)
            }
        }
    }

    // Anatomia frissitese minden valtozas utan
    void updateAnatomy(const FullereneGrid& grid) {
        validPaths.clear();
        isAnomaly = false;

        if (tiles.empty()) return;

        if (tiles.size() == 1) {
            validPaths.push_back({tiles[0]});
            return;
        }

        // Megprobalunk minden egyes testreszrol elindulni, hogy fonalat kepezzunk
        for (int startNode : tiles) {
            std::vector<int> path = {startNode};
            findPathsDFS(startNode, path, grid);
        }

        // Ha nincs egyetlen valid ut sem, akkor ez egy Y-elagazas!
        if (validPaths.empty()) {
            isAnomaly = true;
        }
    }

    // --- SEGÉDFÜGGVÉNYEK A JÁTÉKOS VÁLASZTÁSÁHOZ ---

    std::vector<int> getValidHeads() const {
        std::vector<int> heads;
        for (const auto& path : validPaths) {
            if (std::find(heads.begin(), heads.end(), path.front()) == heads.end()) {
                heads.push_back(path.front());
            }
        }
        return heads;
    }

    std::vector<int> getValidNecks(int chosenHead) const {
        std::vector<int> necks;
        if (tiles.size() < 2) return necks;

        for (const auto& path : validPaths) {
            if (path.front() == chosenHead) {
                if (std::find(necks.begin(), necks.end(), path[1]) == necks.end()) {
                    necks.push_back(path[1]);
                }
            }
        }
        return necks;
    }

    std::vector<int> getValidTails(int chosenHead, int chosenNeck) const {
        std::vector<int> tails;
        if (tiles.size() < 2) return tails;

        for (const auto& path : validPaths) {
            if (path.front() == chosenHead && path[1] == chosenNeck) {
                if (std::find(tails.begin(), tails.end(), path.back()) == tails.end()) {
                    tails.push_back(path.back());
                }
            }
        }
        return tails;
    }

    // Beallitja a kigyo fizikai sorrendjet (tiles) a jatekos altal kivalasztott fonal alapjan
    void lockPhysicalAnatomy(int head, int neck, int tail) {
        for (const auto& path : validPaths) {
            if (path.front() == head && path.back() == tail) {
                if (tiles.size() > 1 && path[1] != neck) continue;

                tiles = path; // A kigyo fizikai valosaga mostantol ez az ut!
                break;
            }
        }
    }
};


class SnakeEngine {
private:
    FullereneGrid grid;
    std::map<int, Player> boardState;
    std::vector<Snake> snakes;
    int nextSnakeId = 1;

    Player getOpponent(Player p) const {
        if (p == Player::Player1) return Player::Player2;
        if (p == Player::Player2) return Player::Player1;
        return Player::None;
    }

    Snake* getSnakeById(int id) {
        for (auto& s : snakes) {
            if (s.id == id) return &s;
        }
        return nullptr;
    }

    int getSnakeIdByTile(int tileId) const {
        for (const auto& s : snakes) {
            if (std::find(s.tiles.begin(), s.tiles.end(), tileId) != s.tiles.end()) {
                return s.id;
            }
        }
        return -1;
    }


public:

    const std::vector<Snake>& getSnakes() const { return snakes; }

    GamePhase currentPhase = GamePhase::Placement;

    // A definíció kikerült, csak a számláló marad!
    int movesSinceLastBite = 0; // 3 kör = 6 lépés

    // ========================================================
    // VÉGJÁTÉK FELTÉTELEK ELLENŐRZÉSE
    // ========================================================
    // ========================================================
    // VÉGJÁTÉK FELTÉTELEK ELLENŐRZÉSE
    // ========================================================
    Winner checkGameOver() {
        int p1Snakes = 0, p2Snakes = 0;
        int p1MaxLength = 0, p2MaxLength = 0;

        for (const auto& s : snakes) {
            if (s.owner == Player::Player1) {
                p1Snakes++;
                p1MaxLength = std::max(p1MaxLength, s.getLength());
            } else if (s.owner == Player::Player2) {
                p2Snakes++;
                p2MaxLength = std::max(p2MaxLength, s.getLength());
            }
        }

        // 2. Szabály (Eredeti): Teljes megsemmisülés
        if (p1Snakes == 0 && p2Snakes > 0) return Winner::Player2;
        if (p2Snakes == 0 && p1Snakes > 0) return Winner::Player1;
        if (p1Snakes == 0 && p2Snakes == 0) return Winner::Tie; // Kölcsönös megsemmisülés

        // ÚJ SZABÁLY: Lebénulás. Ha valakinek csak 1 hosszu kigyoja maradt (nem tud lepni vele), azonnal veszit.
        bool p1Paralyzed = (p1Snakes > 0 && p1MaxLength == 1);
        bool p2Paralyzed = (p2Snakes > 0 && p2MaxLength == 1);

        if (p1Paralyzed && !p2Paralyzed) return Winner::Player2;
        if (p2Paralyzed && !p1Paralyzed) return Winner::Player1;
        if (p1Paralyzed && p2Paralyzed) return Winner::Tie; // Ha valamilyen oknál fogva egyszerre bénulnak le

        // 3. Szabály: Két, harcban álló hernyó van, és 3 körön át (6 lépés) nincs harapás
        if (p1Snakes == 1 && p2Snakes == 1 && movesSinceLastBite >= 6) {
            if (p1MaxLength > p2MaxLength) return Winner::Player1;
            if (p2MaxLength > p1MaxLength) return Winner::Player2;
            return Winner::Tie; // Azonos hossz esetén döntetlen
        }

        return Winner::None; // A játék folytatódik
    }

    SnakeEngine() {
        for (int i = 1; i <= 72; ++i) {
            boardState[i] = Player::None;
        }
    }

    std::vector<int> getValidPlacements(Player currentPlayer) {
        std::vector<int> validMoves;
        Player opponent = getOpponent(currentPlayer);

        for (int i = 1; i <= 72; ++i) {
            //1.csak eres mezore tehetunk
            if (boardState[i] != Player::None) continue;

            bool isNearOpponent = false;
            std::set<int> adjacentMySnakeIds;

            const Tile& currentTile = grid.getTile(i);

            //szomszedok vizsgalata (ellenséges aura es sajat izek osszeolvasztasa)
            for (int neighborId : currentTile.edgeNeighbors) {
                if (neighborId != -1) {
                    Player neighborOwner = boardState[neighborId];
                    if (neighborOwner == opponent) {
                        isNearOpponent = true;
                        break;
                    }
                    else if (neighborOwner == currentPlayer) {
                        adjacentMySnakeIds.insert(getSnakeIdByTile(neighborId));
                    }
                }
            }

            //ha ellenseg aurajaban van, illegalis
            if (isNearOpponent) continue;

            validMoves.push_back(i);
        }
        return validMoves;
    }


    bool placeSegment(int tileId, Player p) {
        std::vector<int> valid = getValidPlacements(p);
        if (std::find(valid.begin(), valid.end(), tileId) == valid.end()) {
            return false;
        }

        boardState[tileId] = p;
        bool isPentagon = grid.isPentagon(tileId);

        std::set<int> adjacentMySnakeIds;
        for (int neighborId : grid.getTile(tileId).edgeNeighbors) {
            if (neighborId != -1 && boardState[neighborId] == p) {
                adjacentMySnakeIds.insert(getSnakeIdByTile(neighborId));
            }
        }

        if (adjacentMySnakeIds.empty()) {
            Snake newSnake;
            newSnake.id = nextSnakeId++;
            newSnake.owner = p;
            newSnake.tiles.push_back(tileId);
            newSnake.touchesPentagon = isPentagon;
            newSnake.updateAnatomy(grid);
            snakes.push_back(newSnake);
        }
        else if (adjacentMySnakeIds.size() == 1) {
            int existingId = *adjacentMySnakeIds.begin();
            Snake* existingSnake = getSnakeById(existingId);
            if (existingSnake) {
                existingSnake->tiles.push_back(tileId);
                if (isPentagon) existingSnake->touchesPentagon = true;
                existingSnake->updateAnatomy(grid);
            }
        }
        else {
            Snake mergedSnake;
            mergedSnake.id = nextSnakeId++;
            mergedSnake.owner = p;
            mergedSnake.tiles.push_back(tileId);
            mergedSnake.touchesPentagon = isPentagon;

            for (int snakeId : adjacentMySnakeIds) {
                Snake* oldSnake = getSnakeById(snakeId);
                if (oldSnake) {
                    mergedSnake.tiles.insert(mergedSnake.tiles.end(), oldSnake->tiles.begin(), oldSnake->tiles.end());
                    if (oldSnake->touchesPentagon) {
                        mergedSnake.touchesPentagon = true;
                    }
                }
            }

            mergedSnake.updateAnatomy(grid);

            snakes.erase(std::remove_if(snakes.begin(), snakes.end(),
                [&adjacentMySnakeIds](const Snake& s) {
                    return adjacentMySnakeIds.count(s.id) > 0;
                }), snakes.end());

            snakes.push_back(mergedSnake);
        }

        return true;
    }


    //Visszaadja, hogy egy adott jatekos sikeresen teljesitette-e a lerakasi fazis felteteleit
    bool validatePlayerInventory(Player p) {
        std::vector<int> lengths;

        for (const auto& s : snakes) {
            if (s.owner == p) {
                //1.feltetel: minden kigyonak erintenie KELL otszoget
                if (!s.touchesPentagon) {
                    return false;
                }

                //Vegig tud-e menni rajta a fonal? (Hurok ENGEDELYEEZVE, de Y-elagazas TILTVA)
                // Y-elagazas az, ha 3 vagy tobb vegpontja (feje) van az alakzatnak.
                if (s.isAnomaly > 2) return false;

                lengths.push_back(s.getLength());
            }
        }
        //2.feltetel: Pontosan 4 darab kigyonak kell lennie
        if (lengths.size() != 4) {
            return false;
        }
        //3.feltetel: A hosszaknak pontosan 1, 2, 3 es 4-nek kell lenniuk
        std::sort(lengths.begin(), lengths.end());
        if (lengths[0] != 1 || lengths[1] != 2 || lengths[2] != 3 || lengths[3] != 4) {
            return false;
        }

        return true;
    }


    //Mozgasi fazis

    //visszaadja azt a mezot (nyakat), ami kozvetlenul csatlakozik a kivalasztott fejhez
    int getConnectedNeck(const Snake& s, int headId) {
        if (s.getLength() < 2) return -1;

        for (int t : s.tiles) {
            if (t != headId) {
                const auto& neighbors = grid.getTile(headId).edgeNeighbors;
                if (std::find(neighbors.begin(), neighbors.end(), t) != neighbors.end()) {
                    return t; //megtalaltuk a fejhez csatlakozo izt
                }
            }
        }
        return -1;
    }

    //a mozgas tipusanak meghatarozasa
    enum class MoveType { Invalid, Step, Nod };

    //Eldonti a szabalyok alapjan, hogy a tervezett celmezo milyen mozgast eredmenyez
    MoveType determineMoveType(int headId, int neckId, int targetId) {
        const Tile& headTile = grid.getTile(headId);


        if (std::find(headTile.edgeNeighbors.begin(), headTile.edgeNeighbors.end(), targetId) == headTile.edgeNeighbors.end()) {
            return MoveType::Invalid; //nem lapszomszed
        }
        if (targetId == neckId) return MoveType::Invalid; //visszafele a sajat nyakra nem lephet

        if (grid.isPentagon(headId)) {
            //OTSZOG SZABALY: Barmelyik szabad szomszedra lephet
            return MoveType::Step;
        } else {
            //HATSZOG SZABALY: Csak egyenesen, vagy biccent
            const Tile& neckTile = grid.getTile(neckId);
            bool targetIsAdjacentToNeck = (std::find(neckTile.edgeNeighbors.begin(), neckTile.edgeNeighbors.end(), targetId) != neckTile.edgeNeighbors.end());

            if (targetIsAdjacentToNeck) return MoveType::Nod; //biccentes (Fej es Nyak kozos szomszedja)

            int oppositeToNeck = grid.getOppositeNeighbor(headId, neckId);
            if (targetId == oppositeToNeck) return MoveType::Step; //egyenes lepes (Kuszik)

            return MoveType::Invalid;
        }
    }

    //mozgasi fazis fo fuggvenye
    //mozgasi fazis fo fuggvenye
    bool processMovement(int headId, int targetId, Player currentPlayer) {
        bool biteOccurred = false; // Figyeljük a harapást
        int currentSnakeId = -1;
        Snake* s = nullptr;
        for (auto& snake : snakes) {
            if (snake.owner == currentPlayer) {
                std::vector<int> validHeads = snake.getValidHeads();
                if (std::find(validHeads.begin(), validHeads.end(), headId) != validHeads.end()) {
                    s = &snake;
                    currentSnakeId = s->id; // Elmentjuk az ID-t a memoria-vedelemhez!
                    break;
                }
            }
        }

        if (!s) { std::cout << "Hiba: Ez a mezo nem a te hernyod feje!\n"; return false; }
        if (s->getLength() == 1) { std::cout << "Hiba: Az 1 hosszu hernyo nem mozoghat!\n"; return false; }
        if (s->isAnomaly) { std::cout << "Hiba: Ez a hernyo ANOMALIA (Y-alak/Hurok) allapotban van! Elobb gyogyitanod kell (iz levagasa)!\n"; return false; }

        int neckId = getConnectedNeck(*s, headId);

        MoveType type = determineMoveType(headId, neckId, targetId);
        if (type == MoveType::Invalid) {
            std::cout << "Hiba: Hatszogon csak egyenesen haladhatsz, vagy biccenthetsz!\n";
            return false;
        }

        // Kiszamoljuk, melyik farok fog leesni
        int tailToRemove = -1;
        if (type == MoveType::Step) {
            tailToRemove = (headId == s->tiles.front()) ? s->tiles.back() : s->tiles.front();
        }
        else if (type == MoveType::Nod) {
            tailToRemove = headId;
        }

        // ========================================================
        // 1. ÜTKÖZÉSVIZSGÁLAT: HARC ÉS SAJÁT HERNYÓ
        // ========================================================

        // Ha a celmezo foglalt, de az nem a most epp felemelkedo farkunk:
        if (boardState[targetId] != Player::None && targetId != tailToRemove) {

            if (boardState[targetId] == currentPlayer) {
                std::cout << "Hiba: Nem lephetsz a sajat hernyodra!\n";
                return false;
            }
            else if (boardState[targetId] == getOpponent(currentPlayer)) {
                std::cout << ">> HARAPAS!\n";
                biteOccurred = true; // rogzitjuk, hogy tortent harapas
                int victimSnakeId = getSnakeIdByTile(targetId);
                Snake* victim = getSnakeById(victimSnakeId);

                if (victim) {
                    // Eltávolítjuk a célmezőt a megharapott kígyóból
                    victim->tiles.erase(std::remove(victim->tiles.begin(), victim->tiles.end(), targetId), victim->tiles.end());
                    boardState[targetId] = Player::None; // Ideiglenesen ures lesz, amig rá nem lépünk

                    if (victim->tiles.empty()) {
                        // A hernyó megsemmisült (1 hosszú volt)
                        snakes.erase(std::remove_if(snakes.begin(), snakes.end(), [victimSnakeId](const Snake& snake){ return snake.id == victimSnakeId; }), snakes.end());
                    } else {
                        // KETTÉSZAKADÁS VIZSGÁLATA (Komponens keresés BFS-sel)
                        std::vector<std::vector<int>> components;
                        std::set<int> remaining(victim->tiles.begin(), victim->tiles.end());

                        while (!remaining.empty()) {
                            int start = *remaining.begin();
                            std::vector<int> comp;
                            std::vector<int> q = {start};
                            remaining.erase(start);
                            int qHead = 0;

                            while (qHead < q.size()) {
                                int curr = q[qHead++];
                                comp.push_back(curr);
                                for (int n : grid.getTile(curr).edgeNeighbors) {
                                    if (n != -1 && remaining.count(n)) {
                                        q.push_back(n);
                                        remaining.erase(n);
                                    }
                                }
                            }
                            components.push_back(comp);
                        }

                        // Az elso darab marad a regi kigyoban
                        victim->tiles = components[0];
                        victim->updateAnatomy(grid);

                        // Ha tobb reszre szakadt, az uj darabok uj kigyokkent szuletnek meg!
                        for (size_t i = 1; i < components.size(); ++i) {
                            Snake newSnake;
                            newSnake.id = nextSnakeId++;
                            newSnake.owner = getOpponent(currentPlayer);
                            newSnake.tiles = components[i];

                            newSnake.touchesPentagon = false;
                            for (int t : newSnake.tiles) if (grid.isPentagon(t)) newSnake.touchesPentagon = true;

                            newSnake.updateAnatomy(grid);
                            snakes.push_back(newSnake);
                        }
                    }

                    // KRIITKUS: A snakes.push_back() vagy erase() miatt a memoria ujrafoglalkozhatott!
                    // Ujra le kell kernunk a sajat kigyonk pointeret, nehogy elszalljon a program (Dangling Pointer):
                    s = getSnakeById(currentSnakeId);
                }
            }
        }

        // ========================================================
        // 2. MOZGÁS VÉGREHAJTÁSA A TÁBLÁN ÉS A VEKTORBAN
        // ========================================================

        std::vector<int> simulatedBody = s->tiles;

        if (type == MoveType::Step) {
            // LÉPÉS: A farok eltunik, a test utana huzodik
            simulatedBody.erase(std::remove(simulatedBody.begin(), simulatedBody.end(), tailToRemove), simulatedBody.end());

            if (headId == s->tiles.front()) simulatedBody.insert(simulatedBody.begin(), targetId);
            else simulatedBody.push_back(targetId);
        }
        else if (type == MoveType::Nod) {
            // BICCENTÉS: Nem törlünk (erase) semmit a vektorbol,
            // csak siman felulirjuk a regi fej mezojeit a celmezovel!
            if (headId == s->tiles.front()) simulatedBody.front() = targetId;
            else simulatedBody.back() = targetId;
        }

        boardState[tailToRemove] = Player::None;
        boardState[targetId] = currentPlayer;
        s->tiles = simulatedBody;

        // ========================================================
        // 3. FÚZIÓ: ÖSSZEOLVADÁS SAJÁT HERNYÓVAL
        // ========================================================

        std::set<int> snakesToMerge;
        for (int t : s->tiles) {
            for (int n : grid.getTile(t).edgeNeighbors) {
                // Ha valamelyik szomszedunk a sajatunk, de nem mi magunk vagyunk:
                if (n != -1 && boardState[n] == currentPlayer) {
                    int neighborSnakeId = getSnakeIdByTile(n);
                    if (neighborSnakeId != s->id && neighborSnakeId != -1) {
                        snakesToMerge.insert(neighborSnakeId);
                    }
                }
            }
        }

        if (!snakesToMerge.empty()) {
            std::cout << ">> OSSZEOLVADAS SAJAT HERNYOVAL!\n";
            for (int mId : snakesToMerge) {
                Snake* mSnake = getSnakeById(mId);
                if (mSnake) {
                    // Csatoljuk a mezoket
                    s->tiles.insert(s->tiles.end(), mSnake->tiles.begin(), mSnake->tiles.end());
                    // Orokli az otszoget
                    if (mSnake->touchesPentagon) s->touchesPentagon = true;
                }
            }

            // Toroljuk a rendszerbol azokat a kigyokat, amik beolvadtak
            snakes.erase(std::remove_if(snakes.begin(), snakes.end(),
                [&snakesToMerge](const Snake& snake) {
                    return snakesToMerge.count(snake.id) > 0;
                }), snakes.end());

            // Ujra bekerjuk a pointert a biztonsag kedveert
            s = getSnakeById(currentSnakeId);
        }

        // ========================================================
        // 4. ANATÓMIA FRISSÍTÉSE (Y-ALAK FELISMERÉSE)
        // ========================================================

        // Ez a függvény automatikusan végigfuttatja a DFS-t.
        // Ha a harapásból vagy fúzióból Y-alak lett, az s->isAnomaly = true lesz, és
        // a kövi körben a játékos nem léphet majd ezzel a kígyóval!
        s->updateAnatomy(grid);

        bool hasPentagon = false;
        for (int t : s->tiles) {
            if (grid.isPentagon(t)) hasPentagon = true;
        }
        s->touchesPentagon = hasPentagon;

        //szamlalo frissitese
        if (biteOccurred) movesSinceLastBite = 0;
        else movesSinceLastBite++;

        return true;
    }


    // ========================================================
    // ANOMÁLIA GYÓGYÍTÁSA (ÍZ LEVÁGÁSA)
    // ========================================================
    bool healAnomaly(int tileId, Player currentPlayer) {
        int snakeId = getSnakeIdByTile(tileId);
        if (snakeId == -1) return false;

        Snake* s = getSnakeById(snakeId);
        // Csak a sajat, es tenylegesen anomalias kigyohoz nyulhat!
        if (!s || s->owner != currentPlayer || !s->isAnomaly) return false;

        // 1. Mezo torlese a kigyobol es a tablarol
        s->tiles.erase(std::remove(s->tiles.begin(), s->tiles.end(), tileId), s->tiles.end());
        boardState[tileId] = Player::None;

        // Ha a kigyo teljesen elpusztult a vagas miatt
        if (s->tiles.empty()) {
            snakes.erase(std::remove_if(snakes.begin(), snakes.end(),
                [snakeId](const Snake& snake){ return snake.id == snakeId; }), snakes.end());
            return true;
        }

        // 2. KETTÉSZAKADÁS VIZSGÁLATA (Ha a közepéből vágott ki egyet)
        std::vector<std::vector<int>> components;
        std::set<int> remaining(s->tiles.begin(), s->tiles.end());

        while (!remaining.empty()) {
            int start = *remaining.begin();
            std::vector<int> comp;
            std::vector<int> q = {start};
            remaining.erase(start);
            int qHead = 0;

            while (qHead < q.size()) {
                int curr = q[qHead++];
                comp.push_back(curr);
                for (int n : grid.getTile(curr).edgeNeighbors) {
                    if (n != -1 && remaining.count(n)) {
                        q.push_back(n);
                        remaining.erase(n);
                    }
                }
            }
            components.push_back(comp);
        }

        // Az elso darab marad a regi kigyoban (es ujra lefuttatjuk rajta a DFS-t, hogy kideruljon, meggyogyult-e!)
        s->tiles = components[0];
        s->touchesPentagon = false;
        for (int t : s->tiles) if (grid.isPentagon(t)) s->touchesPentagon = true;
        s->updateAnatomy(grid);

        // Ha tobb reszre szakadt, az uj darabok uj kigyokkent szuletnek meg
        for (size_t i = 1; i < components.size(); ++i) {
            Snake newSnake;
            newSnake.id = nextSnakeId++;
            newSnake.owner = currentPlayer;
            newSnake.tiles = components[i];

            newSnake.touchesPentagon = false;
            for (int t : newSnake.tiles) if (grid.isPentagon(t)) newSnake.touchesPentagon = true;

            // Ezeken is lefut a DFS ellenorzes
            newSnake.updateAnatomy(grid);
            snakes.push_back(newSnake);
        }

        //szamlalo frissitese

        movesSinceLastBite++;
        return true;
    }

    //Kiiratas / tszt


    void setupTestBoard() {
        //1.jatekos
        placeSegment(1, Player::Player1); // Hossz 1 (Otszog)

        placeSegment(13, Player::Player1); // Hossz 2 (Otszog)
        placeSegment(14, Player::Player1); // (Hatszog)

        placeSegment(25, Player::Player1); // Hossz 3 (Otszog)
        placeSegment(26, Player::Player1); // (Hatszog)
        placeSegment(28, Player::Player1); // (Hatszog, szemből)

        placeSegment(37, Player::Player1); // Hossz 4 (Otszog)
        placeSegment(38, Player::Player1); // (Hatszog)
        placeSegment(40, Player::Player1); // (Hatszog)
        placeSegment(21, Player::Player1); // (Atkuszik a 19-es gyurujere)

        //2.jatekos
        placeSegment(67, Player::Player2); // Hossz 1 (Otszog)

        placeSegment(55, Player::Player2); // Hossz 2 (Otszog)
        placeSegment(56, Player::Player2); // (Hatszog)

        placeSegment(43, Player::Player2); // Hossz 3 (Otszog)
        placeSegment(44, Player::Player2); // (Hatszog)
        placeSegment(46, Player::Player2); // (Hatszog)

        placeSegment(31, Player::Player2); // Hossz 4 (Otszog)
        placeSegment(32, Player::Player2); // (Hatszog)
        placeSegment(34, Player::Player2); // (Hatszog)
        placeSegment(53, Player::Player2); // (Atkuszik az 49-os gyurujere)

        currentPhase = GamePhase::Movement;
    }


    void printPlayerSnakes(Player p) {
        std::cout << "Jatekos " << (p == Player::Player1 ? "1" : "2") << " kigyoi:\n";
        for (const auto& s : snakes) {
            if (s.owner == p) {
                std::cout << " - Kigyo ID: " << s.id
                          << " | Hossz: " << s.getLength()
                          << " | Erint otszoget: " << (s.touchesPentagon ? "Igen" : "Nem")
                          << "\n   Mezok: ";
                for (int t : s.tiles) std::cout << t << " ";
                std::cout << "\n   Fejek (Valid): ";
                for (int h : s.getValidHeads()) std::cout << h << " ";
                std::cout << "\n";
            }
        }
        std::cout << "-----------------------\n";
    }



static void runPlacementTestsToFile(const std::string& filename) {
        std::ofstream out(filename);
        if (!out.is_open()) {
            std::cerr << "Hiba: Nem sikerult letrehozni a teszt fajlt!\n";
            return;
        }

        out << "LERAKASI FAZIS - AUTOMATIKUS TESZTEK\n\n";


        //1.TESZT: Lapszomszed es Utkozes
        out << "1. TESZT: Lapszomszed es Utkozes\n";
        SnakeEngine e1;
        bool t1_succ = e1.placeSegment(1, Player::Player1);
        bool t1_f1 = e1.placeSegment(1, Player::Player2);
        bool t1_f2 = e1.placeSegment(2, Player::Player2);

        out << "  1. lepes: player1 letesz egy izt az 1-es mezore -> " << (t1_succ ? "SIKERES" : "HIBA") << "\n";
        out << "  2. lepes: plyaer2 letesz egy izt az 1-es mezore -> " << (!t1_f1 ? "BLOKKOLVA (Foglalt)" : "HIBA") << "\n";
        out << "  3. lepes: player2 letesz egy izt a 2-es mezore -> " << (!t1_f2 ? "BLOKKOLVA (lapszomszed)" : "HIBA") << "\n\n";


        //2.TESZT: Alakzat engedelyezese a lerakasnal (hurok / y)
        out << "2. TESZT: Alakzat engedelyezese a lerakasnal (hurok/y)\n";
        SnakeEngine e2;
        e2.placeSegment(31, Player::Player2);
        e2.placeSegment(32, Player::Player2);
        e2.placeSegment(34, Player::Player2);
        bool t2_succ = e2.placeSegment(33, Player::Player2);

        out << "  player2 meglevo kigyoja: 31, 32, 34\n";
        out << "  lepes a 33-as mezore (hurok/Y) -> " << (t2_succ ? "SIKERES (Engedelyezve)" : "HIBA") << "\n\n";

        //3.TESZT: Anatomiai halmazok
        out << "3.TESZT: Anatomiai halmazok generalasa\n";
        SnakeEngine e3;
        e3.placeSegment(31, Player::Player2);
        e3.placeSegment(32, Player::Player2);
        e3.placeSegment(34, Player::Player2);

        for (const auto& s : e3.snakes) {
            if (s.getLength() == 3) {
                out << "  Kigyo ID: " << s.id << " (Hossz: " << s.getLength() << ")\n";
                out << "    Mezok:  "; for (int x : s.tiles) out << x << " "; out << "\n";
                out << "    Valid Paths Count: " << s.validPaths.size() << "\n";

                bool t3_pass = (s.getValidHeads().size() == 2 && !s.isAnomaly);
                out << "  Eredmeny: " << (t3_pass ? "HELYES" : "HIBAS") << "\n\n";
            }
        }

        //4.TESZT: Otszog-erintes oroklodese
        out << "4. TESZT: Otszog-erintes oroklodese\n";
        SnakeEngine e4;
        e4.placeSegment(8, Player::Player1); // hatszog
        e4.placeSegment(7, Player::Player1); // otszog

        for (const auto& s : e4.snakes) {
            if (s.getLength() == 2) {
                out << "  player1 osszeolvadt kigyoja (8, 7)\n";
                out << "  Otszoget erint: " << (s.touchesPentagon ? "IGEN" : "NEM (Hiba)") << "\n\n";
            }
        }


        //5.TESZT: szabalyok ellenorzese
        out << "5. TESZT: Hosszak ellenorzese\n";
        SnakeEngine e5;

        //kigyok manualis feltoltese
        Snake s1; s1.owner = Player::Player1; s1.touchesPentagon = true; s1.tiles = {1};
        Snake s2; s2.owner = Player::Player1; s2.touchesPentagon = true; s2.tiles = {13, 14};
        Snake s3; s3.owner = Player::Player1; s3.touchesPentagon = true; s3.tiles = {25, 26, 28};
        Snake s4; s4.owner = Player::Player1; s4.touchesPentagon = true; s4.tiles = {37, 38, 40, 22};
        // Anatomia frissitese, hogy a fonal-szures mukodjon a 5. tesztben is
        s1.updateAnatomy(e5.grid); s2.updateAnatomy(e5.grid); s3.updateAnatomy(e5.grid); s4.updateAnatomy(e5.grid);
        e5.snakes.insert(e5.snakes.end(), {s1, s2, s3, s4});

        Snake s5; s5.owner = Player::Player2; s5.touchesPentagon = true; s5.tiles = {67};
        Snake s6; s6.owner = Player::Player2; s6.touchesPentagon = true; s6.tiles = {55};
        Snake s7; s7.owner = Player::Player2; s7.touchesPentagon = true; s7.tiles = {43, 44, 46, 11};
        Snake s8; s8.owner = Player::Player2; s8.touchesPentagon = true; s8.tiles = {31, 32, 34, 53};
        s5.updateAnatomy(e5.grid); s6.updateAnatomy(e5.grid); s7.updateAnatomy(e5.grid); s8.updateAnatomy(e5.grid);
        e5.snakes.insert(e5.snakes.end(), {s5, s6, s7, s8});

        bool p1_val = e5.validatePlayerInventory(Player::Player1);
        bool p2_val = e5.validatePlayerInventory(Player::Player2);

        out << "  plaer 1 kigyo hosszak: 1, 2, 3, 4: \n";
        out << " {1}, {13, 14}, {25, 26, 28}, {37, 38, 40, 22}\n";
        out << "  Ellenorzes: " << (p1_val ? "SZABALYOS" : "SZABALYTALAN") << "\n\n";
        out << "  player 2 kigyo hosszak: 1, 1, 4, 4: \n";
        out << " {67}, {55}, {43, 44, 46, 11}, {31, 32, 34, 53}\n";
        out << "  Ellenorzes: " << (!p2_val ? "SZABALYTALAN" : "SZABALYOS (Hiba)") << "\n\n";


        //6.TESZT: Egyenesseg ellenorzese
        out << "6. TESZT: Egyenesseg ellenorzese\n";
        SnakeEngine e6;
        //kigyok manualis feltoltese
        Snake e6_s1; s1.owner = Player::Player1; s1.touchesPentagon = true; s1.tiles = {1};
        Snake e6_s2; s2.owner = Player::Player1; s2.touchesPentagon = true; s2.tiles = {13, 14};
        Snake e6_s3; s3.owner = Player::Player1; s3.touchesPentagon = true; s3.tiles = {25, 26, 28};
        Snake e6_s4; s4.owner = Player::Player1; s4.touchesPentagon = true; s4.tiles = {37, 38, 40, 41};

        e6_s1.updateAnatomy(e6.grid); e6_s2.updateAnatomy(e6.grid); e6_s3.updateAnatomy(e6.grid); e6_s4.updateAnatomy(e6.grid);
        e6.snakes.insert(e6.snakes.end(), {e6_s1, e6_s2, e6_s3, e6_s4});

        bool p1_val_shape = e6.validatePlayerInventory(Player::Player1);

        out << "  player 1 kigyo hosszak: 1, 2, 3, 4, DE a 4-es kigyo Y-alaku!\n";
        out << " {1}, {13, 14}, {25, 26, 28}, {37, 38, 40, 41}\n";
        out << "  Ellenorzes: " << (!p1_val_shape ? "SZABALYTALAN (Helyesen kiszurte az elagazast)" : "SZABALYOS (Hiba)") << "\n\n";

        out << "TESZTEK BEFEJEZVE.\n";
        out.close();
    }

//MOZGASOS FAZIS TESZT
static void runMovementTestsToFile(const std::string& filename) {
        std::ofstream out(filename);
        if (!out.is_open()) {
            std::cerr << "Hiba: Nem sikerult letrehozni a mozgas teszt fajlt!\n";
            return;
        }

        out << "MOZGASI FAZIS - AUTOMATIKUS TESZTEK\n\n";

        // ========================================================
        // 1. TESZT: Alapmozgas (Kuszas es Biccentes)
        // ========================================================
        out << "1. TESZT: KUSZAS ES BICCENTES\n";
        SnakeEngine e1;
        e1.placeSegment(1, Player::Player1);
        e1.placeSegment(2, Player::Player1);
        e1.placeSegment(14, Player::Player1);
        e1.currentPhase = GamePhase::Movement; // Kezi fazisvaltas a teszthez


        out << "  FEHER kigyo kezdoallapota (1, 2, 14). Fejek: 1, 14.\n";

        // Biccentes a 14-es fejjel a 13-as mezore (nyak a 2-es)
        bool t1_nod = e1.processMovement(14, 3, Player::Player1);
        out << "  Biccentes (14 -> 13) eredmenye: " << (t1_nod ? "SIKERES" : "HIBA") << "\n";

        // Kuszas az 1-es fejjel a 7-esre (farok a 13 leesik)
        bool t1_step = e1.processMovement(1, 7, Player::Player1);
        out << "  Kuszas (1 -> 7) eredmenye: " << (t1_step ? "SIKERES" : "HIBA") << "\n";

        Snake* s1 = e1.getSnakeById(1);
        if (s1) {
            out << "  Vegso allapot: ";
            for (int t : s1->tiles) out << t << " ";
            out << " (Vart: 7 2 1)\n\n";
        }

        // ========================================================
        // 2. TESZT: Harapas es Ketteszakadas
        // ========================================================
        out << "2. TESZT: HARAPAS ES KETTESZAKADAS\n";
        SnakeEngine e2;
        e2.placeSegment(1, Player::Player1); // FEHER
        e2.placeSegment(2, Player::Player1);

        e2.placeSegment(13, Player::Player2); // FEKETE
        e2.placeSegment(14, Player::Player2);
        e2.placeSegment(15, Player::Player2);
        e2.currentPhase = GamePhase::Movement;

        out << "  FEHER kigyo (1, 2). FEKETE kigyo (13, 14, 15).\n";
        out << "  FEHER (2-es fej) beleharap FEKETE kozepebe (14-es mezo).\n";

        bool t2_bite = e2.processMovement(2, 14, Player::Player1);
        out << "  Harapas eredmenye: " << (t2_bite ? "SIKERES" : "HIBA") << "\n";

        int blackSnakeCount = 0;
        for (const auto& s : e2.snakes) {
            if (s.owner == Player::Player2) blackSnakeCount++;
        }
        out << "  FEKETE kigyok szama a harapas utan: " << blackSnakeCount << " (Vart: 2 darab 1 hosszu)\n\n";

        // ========================================================
        // 3. TESZT: Fuzio Mozgas Kozben
        // ========================================================
        out << "3. TESZT: FUZIO MOZGAS KOZBEN\n";
        SnakeEngine e3;
        e3.placeSegment(1, Player::Player1); // 1 hosszu kigyo
        e3.placeSegment(13, Player::Player1); // 2 hosszu kigyo
        e3.placeSegment(14, Player::Player1);
        e3.currentPhase = GamePhase::Movement;

        out << "  FEHER kigyo A (1), FEHER kigyo B (13, 14).\n";
        out << "  Kigyo A az 1-esrol a 7-esre lep, ami lapszomszedja a 13-nak.\n";

        // Ideiglenesen 2 hosszura noveljuk az A kigyot, hogy lephessen (1 hosszu nem mozoghat a szabaly szerint)
        e3.placeSegment(6, Player::Player1);
        bool t3_fuse = e3.processMovement(1, 7, Player::Player1);

        out << "  Mozgas eredmenye: " << (t3_fuse ? "SIKERES" : "HIBA") << "\n";
        out << "  FEHER kigyok szama a tablan: " << e3.snakes.size() << " (Vart: 1 darab osszeolvadt kigyo)\n\n";

        // ========================================================
        // 4. TESZT: Anomalia Generalodas es Gyogyitas
        // ========================================================
        out << "4. TESZT: ANOMALIA (Y-ALAK) LETREHOZASA ES GYOGYITASA\n";
        SnakeEngine e4;
        e4.placeSegment(1, Player::Player1);
        e4.placeSegment(2, Player::Player1);
        e4.placeSegment(14, Player::Player1);

        e4.placeSegment(3, Player::Player1); // Egy masik kigyo, ami be fog olvadni
        e4.placeSegment(4, Player::Player1);
        e4.currentPhase = GamePhase::Movement;

        out << "  FEHER kigyo A (1, 2, 14), FEHER kigyo B (3, 4).\n";
        out << "  Kigyo B a 3-as fejjel az 1-esre akar lepni, de az FOGLALT SAJAT, igy nem lephet ra (nem haraphatja meg magat).\n";

        bool t4_selfbite = e4.processMovement(3, 1, Player::Player1);
        out << "  Sajatba harapas megkiserlese: " << (!t4_selfbite ? "BLOKKOLVA (Helyes)" : "HIBA") << "\n";

        out << "  Kigyo B a 3-as fejjel a 8-asra lep. Ez szomszedos a 2-essel es a 14-essel is -> Y-alak lesz!\n";
        e4.processMovement(3, 8, Player::Player1);

        bool hasAnom = false;
        for (const auto& s : e4.snakes) if (s.isAnomaly) hasAnom = true;
        out << "  Anomalia (Y-alak) letrejott: " << (hasAnom ? "IGEN" : "NEM") << "\n";

        out << "  Gyogyitas: A jatekos levagja a 8-as mezot.\n";
        e4.healAnomaly(8, Player::Player1);

        hasAnom = false;
        for (const auto& s : e4.snakes) if (s.isAnomaly) hasAnom = true;
        out << "  Anomalia a gyogyitas utan: " << (hasAnom ? "IGEN (Hiba)" : "NEM (Sikeres)") << "\n\n";

        out << "TESZTEK BEFEJEZVE.\n";
        out.close();
    }


    // ========================================================
    // END-TO-END RANDOM JÁTSZMA SZIMULÁCIÓ
    // ========================================================
    static void runSimulationToFile(const std::string& filename) {
        std::ofstream out(filename);
        if (!out.is_open()) {
            std::cerr << "Hiba: Nem sikerult letrehozni a szimulacios fajlt!\n";
            return;
        }

        out << "TELJES RANDOM JATSZMA SZIMULACIO\n";
        out << "================================\n\n";

        SnakeEngine sim;
        sim.setupTestBoard(); // A szabalyos, megirt tesztpalyaval indul

        Player currentPlayer = Player::Player1;
        int turnCount = 1;
        const int MAX_SIM_TURNS = 300; // Biztonsagi limit, ne fusson a vegtelensegig

        std::srand(28); // Fix seed a determinisztikus, reprodukalhato tesztekert

        while (turnCount <= MAX_SIM_TURNS) {
            out << turnCount << ". lepes: " << (currentPlayer == Player::Player1 ? "FEHER" : "FEKETE") << " ";

            // 1. ANOMÁLIA ELLENŐRZÉS
            bool hasAnomaly = false;
            int tileToRemove = -1;

            for (const auto& s : sim.snakes) {
                if (s.owner == currentPlayer && s.isAnomaly) {
                    hasAnomaly = true;
                    tileToRemove = s.tiles.front(); // Szimulacio lévén, automatikusan levagja a legelso ízt
                    break;
                }
            }

            if (hasAnomaly) {
                out << "[GYOGYITAS] " << tileToRemove << "-es mezo levagva (IZ TORLES)\n";
                sim.healAnomaly(tileToRemove, currentPlayer);
                sim.movesSinceLastBite++; // Gyogyitaskor nincs harapas
            }
            else {
                // 2. ÖSSZES LEHETSÉGES LÉPÉS LEGENERÁLÁSA
                struct Move { int head; int neck; int tail; int target; };
                std::vector<Move> possibleMoves;

                for (const auto& s : sim.snakes) {
                    if (s.owner == currentPlayer && !s.isAnomaly && s.getLength() > 1) {
                        for (int h : s.getValidHeads()) {
                            for (int n : s.getValidNecks(h)) {
                                for (int t : s.getValidTails(h, n)) {

                                    // Végignézzük az összes mezőt (1-72), és megkérdezzük a motort, hova tudunk lépni
                                    for (int targetId = 1; targetId <= 72; ++targetId) {
                                        MoveType type = sim.determineMoveType(h, n, targetId);
                                        if (type != MoveType::Invalid) {

                                            // Önmagunkba nem haraphatunk! Kivéve, ha pont onnan emelkedik fel a farkunk (vagy a fejünk)
                                            int tileToDrop = (type == MoveType::Step) ? t : h;
                                            if (sim.boardState[targetId] != currentPlayer || targetId == tileToDrop) {
                                                possibleMoves.push_back({h, n, t, targetId});
                                            }
                                        }
                                    }

                                }
                            }
                        }
                    }
                }

                if (possibleMoves.empty()) {
                    out << "- NINCS LEHETSEGES LEPES (Holt tér)\n";
                    sim.movesSinceLastBite++;
                }
                else {
                    // Random választunk egy érvényes lépést
                    int r = std::rand() % possibleMoves.size();
                    Move chosen = possibleMoves[r];

                    // Kimentjük az állapotot a lépés ELŐTT
                    int mySnakesBefore = 0, oppTilesBefore = 0;
                    for (const auto& s : sim.snakes) {
                        if (s.owner == currentPlayer) mySnakesBefore++;
                        else oppTilesBefore += s.getLength();
                    }

                    // Fizikai sorrend rögzítése a kiválasztott Hamilton-út alapján
                    for (auto& s : sim.snakes) {
                        if (s.owner == currentPlayer) {
                            std::vector<int> vHeads = s.getValidHeads();
                            if (std::find(vHeads.begin(), vHeads.end(), chosen.head) != vHeads.end()) {
                                s.lockPhysicalAnatomy(chosen.head, chosen.neck, chosen.tail);
                                break;
                            }
                        }
                    }

                    // A lényegi hívás
                    sim.processMovement(chosen.head, chosen.target, currentPlayer);
                    out << "[MOZGAS] " << chosen.head << " -> " << chosen.target;

                    // Ellenőrizzük az állapotot a lépés UTÁN (Harapás és Összeolvadás detektálása)
                    int mySnakesAfter = 0, oppTilesAfter = 0;
                    for (const auto& s : sim.snakes) {
                        if (s.owner == currentPlayer) mySnakesAfter++;
                        else oppTilesAfter += s.getLength();
                    }

                    // Címkék kiírása a sor végére
                    if (oppTilesAfter < oppTilesBefore) out << " (HARAPAS)";
                    if (mySnakesAfter < mySnakesBefore) out << " (OSSZEOLVADAS)";
                    out << "\n";
                }
            }

            // 3. VÉGJÁTÉK (GAMEOVER) ELLENŐRZÉSE
            Winner w = sim.checkGameOver();
            if (w != Winner::None) {
                out << "\n=======================================\n";
                out << ">>> JATEK VEGE (" << turnCount << ". kor)! <<<\n";
                if (w == Winner::Player1) out << "GYOZTES: FEHER\n";
                else if (w == Winner::Player2) out << "GYOZTES: FEKETE\n";
                else out << "EREDMENY: DONTETLEN\n";
                out << "=======================================\n";
                break; // Megszakítja a szimulációt
            }

            currentPlayer = (currentPlayer == Player::Player1) ? Player::Player2 : Player::Player1;
            turnCount++;
        }

        if (turnCount > MAX_SIM_TURNS) {
            out << "\n>>> DONTETLEN (Elertek a " << MAX_SIM_TURNS << " koros biztonsagi limitet) <<<\n";
        }

        out.close();
    }


};

#endif // ONLAB_SNAKE_ENGINE_H