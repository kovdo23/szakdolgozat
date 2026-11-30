#include <iostream>
#include <limits>
#include <vector>
#include <fstream>
#include <string>
#include "fullerene_engine.h"
#include "Fullerene_Chess.h"
#include "Snake_Engine.h"

/*
int main() {
    GameEngine game;
    int onnan, hova;

    std::cout << "--- FULLEREN SAKK MOTOR ELINDULT ---" << std::endl;

    while (!game.gameOver) {
        std::cout << "\nSORON KOVETKEZIK: " << (game.currentTurn == Team::White ? "FEHER" : "FEKETE") << std::endl;
        std::cout << "Melyik mezorol akarsz lepni? (Kilepes: 0): ";
        std::cin >> onnan;
        if (onnan == 0) break;

        // Ellenőrizzük, létezik-e a bábu, mielőtt kiírnánk a szomszédokat
        if (game.pieces.count(onnan)) {
            game.board.printNeighbors(onnan);
        } else {
            std::cout << "[!] Ezen a mezon nincs babu." << std::endl;
            continue;
        }

        std::cout << "Celallomas (hova): ";
        std::cin >> hova;

        // Megnézzük az ütés tényét a lépés előtt (vizuális visszacsatoláshoz)
        bool attack = game.pieces.count(hova) && game.pieces[hova]->team != game.currentTurn;

        // Végrehajtás
        if (game.processMove(onnan, hova)) {
            if (game.gameOver) {
                std::cout << "\n****************************************" << std::endl;
                std::cout << "   GRATULALUNK! A JATEK VEGET ERT.    " << std::endl;
                std::cout << "   GYOZTES: " << (game.currentTurn == Team::Black ? "FEHER" : "FEKETE") << " CSAPAT!" << std::endl;
                std::cout << "****************************************" << std::endl;
                break;
            }

            if (attack) {
                std::cout << ">>> SIKERES UTES! Egy ellenseges egyseg el lett tavolitva." << std::endl;
            } else {
                std::cout << ">>> Sikeres mozgas/csere." << std::endl;
            }
        } else {
            std::cout << ">>> SZABALYTALAN LEPES! Probáld újra." << std::endl;
        }
    }
    return 0;
}
*/

/*

int main() {
    FullereneGrid board;
    std::map<int, Piece*> pieces;

    //babuk inicializalasa dinamikusan
    pieces[1] = new Piece(1, Team::White, PieceType::Flag);
    int wRooks[] = {8, 14, 20, 26, 32};
    for(int pos : wRooks) pieces[pos] = new Piece(pos, Team::White, PieceType::Rook);
    int wBishops[] = {2, 3, 4, 5, 6};
    for(int pos : wBishops) pieces[pos] = new Piece(pos, Team::White, PieceType::bishop);

    pieces[67] = new Piece(67, Team::Black, PieceType::Flag);
    int bRooks[] = {38, 44, 50, 56, 62};
    for(int pos : bRooks) pieces[pos] = new Piece(pos, Team::Black, PieceType::Rook);
    int bBishops[] = {68, 69, 70, 71, 72};
    for(int pos : bBishops) pieces[pos] = new Piece(pos, Team::Black, PieceType::bishop);

    std::cout << "Teszteles inditasa...\n" << std::endl;

    //Unit teszt
    UnitTest(board, "teszt_mozgaster.txt");

    //mindket szinre a kezdoallapot teszt
    InitialStateTest(board, pieces, Team::White, "teszt_kezdo_feher.txt");
    InitialStateTest(board, pieces, Team::Black, "teszt_kezdo_fekete.txt");


    //random jatek teszt
    RandomGameSimulation(board, pieces, "teszt_szimulacio.txt");

    std::cout << "\nTESZTELES BEFEJEZODOTT" << std::endl;

    // Memoria felszabaditas
    for (auto const& [id, piece] : pieces) {
        delete piece;
    }

    return 0;
}
*/


// -- Snake --

void clearCin() {
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

int main() {
    // Tesztek a hatterben
    SnakeEngine::runPlacementTestsToFile("test_results_placement.txt");
    SnakeEngine::runMovementTestsToFile("test_results_movement.txt");
    //SnakeEngine::runSimulationToFile("test_results_simulation.txt");

    SnakeEngine game;
    Player currentPlayer = Player::Player1;

    std::cout << "========================================\n";
    std::cout << "   FULLERENE SNAKE - INDITAS\n";
    std::cout << "========================================\n";
    std::cout << "Szeretned atugrani a lerakast es egy KESZ TESZTPALYAVAL inditani a mozgas fázist? (i/n): ";

    char choice;
    std::cin >> choice;

    if (choice == 'i' || choice == 'I') {
        game.setupTestBoard();
        std::cout << "\n>>> TESZTPALYA SIKERESEN BETOLTVE! Ugras a mozgasra... <<<\n";
    }
    else {
        // ----------------------------------------------------
        // 1. FAZIS: LERAKAS
        // ----------------------------------------------------
        int turnCount = 1;
        const int MAX_TURNS = 20;

        std::cout << "\nUtmutato a lerakashoz:\n";
        std::cout << " - Irj be egy mezo szamot (1-72).\n";
        std::cout << " - Irj be '-1'-et, ha latni akarod a valid mezoket.\n";
        std::cout << " - Irj be '0'-t a kilepeshez.\n";

        while (turnCount <= MAX_TURNS) {
            std::vector<int> validMoves = game.getValidPlacements(currentPlayer);

            if (validMoves.empty()) {
                std::cout << "\n>>> GAME OVER! <<<\n";
                std::cout << "Jatekos " << (currentPlayer == Player::Player1 ? "1" : "2") << " beszorult!\n";
                return 0;
            }

            int tileId;
            bool validPlacement = false;

            while (!validPlacement) {
                std::cout << "\n--- LERAKASI KOR " << turnCount << "/" << MAX_TURNS << " ---\n";
                std::cout << "Jatekos " << (currentPlayer == Player::Player1 ? "1 (FEHER)" : "2 (FEKETE)") << " jon.\nHova raksz izt?: ";

                if (!(std::cin >> tileId)) { clearCin(); continue; }
                if (tileId == 0) return 0;
                if (tileId == -1) {
                    std::cout << "Valid mezok: ";
                    for (int m : validMoves) std::cout << m << " "; std::cout << "\n";
                    continue;
                }

                if (game.placeSegment(tileId, currentPlayer)) {
                    validPlacement = true;
                    std::cout << ">> Sikeres lehelyezes a(z) " << tileId << "-es mezore!\n";
                } else {
                    std::cout << ">> SZABALYTALAN LEPES! (Aura, utkozes, vagy tul hosszu)\n";
                }
            }

            game.printPlayerSnakes(currentPlayer);
            currentPlayer = (currentPlayer == Player::Player1) ? Player::Player2 : Player::Player1;
            turnCount++;
        }

        // BIROI ELLENORZES
        std::cout << "\n========================================\n";
        std::cout << "Biroi ellenorzes (Inventory validacio)...\n";

        bool p1Valid = game.validatePlayerInventory(Player::Player1);
        bool p2Valid = game.validatePlayerInventory(Player::Player2);

        std::cout << "Jatekos 1: " << (p1Valid ? "SZABALYOS" : "SZABALYTALAN") << "\n";
        std::cout << "Jatekos 2: " << (p2Valid ? "SZABALYOS" : "SZABALYTALAN") << "\n";

        if (p1Valid && p2Valid) {
            std::cout << ">> MINDKET JATEKOS SIKERES! Indulhat a mozgas... <<\n";
            game.currentPhase = GamePhase::Movement;
        } else {
            std::cout << ">> GAME OVER! Valaki elrontotta a 1,2,3,4-es keszletet vagy Y-elagazast epitett! <<\n";
            return 0;
        }
    }

    // ----------------------------------------------------
    // 2. FAZIS: MOZGAS ES HARC (HERNYOK HARCA)
    // ----------------------------------------------------
    currentPlayer = Player::Player1;
    int moveTurnCount = 1;

    while (game.currentPhase == GamePhase::Movement) {
        std::cout << "\n========================================\n";
        std::cout << "--- MOZGAS FAZIS | KOR " << moveTurnCount << " ---\n";

        bool validMove = false;
        while (!validMove) {
            std::cout << "Jatekos " << (currentPlayer == Player::Player1 ? "1 (FEHER)" : "2 (FEKETE)") << " jon.\n";
            game.printPlayerSnakes(currentPlayer);

            // ========================================================
            // ANOMÁLIA (Y-ALAK) ELLENŐRZÉS ÉS KÖTELEZŐ GYÓGYÍTÁS
            // ========================================================
            bool hasAnomaly = false;
            for (const auto& s : game.getSnakes()) {
                if (s.owner == currentPlayer && s.isAnomaly) {
                    hasAnomaly = true;
                    break;
                }
            }

            if (hasAnomaly) {
                std::cout << "\n=======================================================\n";
                std::cout << ">>> FIGYELEM! ANOMALIAS HERNYOD (Y-ALAK/HUROK) VAN! <<<\n";
                std::cout << "Ebben a korben nem mozoghatsz! Egy izt el kell tavolitanod\n";
                std::cout << "az anomalias kigyodbol, hogy megprobald meggyogyitani.\n";
                std::cout << "=======================================================\n";

                bool healed = false;
                while (!healed) {
                    std::cout << "Melyik mezot vágod le az anomalias kigyodbol? (0 kilep): ";
                    int tileToRemove;
                    if (!(std::cin >> tileToRemove)) { clearCin(); continue; }
                    if (tileToRemove == 0) { game.currentPhase = GamePhase::GameOver; break; }

                    if (game.healAnomaly(tileToRemove, currentPlayer)) {
                        std::cout << ">> SIKERES METSZES! Ebben a korben mar nem mozoghatsz.\n";
                        healed = true;
                    } else {
                        std::cout << ">> Hibas mezo! Csak a SAJAT, ANOMALIAS kigyod izet tavolithatod el!\n";
                    }
                }

                if (game.currentPhase == GamePhase::GameOver) break;

                // EZ A LÉNYEG: Jelezzuk, hogy az "akcio" megtortent, es atugorjuk a mozgast!
                validMove = true;
                continue;
            }
            // ========================================================




            // 1. KIGYO KIVALASZTASA (ID ALAPJAN)
            std::cout << "Add meg a kigyo ID-t amivel lepni szeretnel (0 kilep): ";
            int selectedSnakeId;
            if (!(std::cin >> selectedSnakeId)) { clearCin(); continue; }
            if (selectedSnakeId == 0) { game.currentPhase = GamePhase::GameOver; break; }

            Snake* activeSnake = nullptr;
            for (const auto& s : game.getSnakes()) {
                if (s.owner == currentPlayer && s.id == selectedSnakeId) {
                    activeSnake = const_cast<Snake*>(&s);
                    break;
                }
            }

            if (!activeSnake) {
                std::cout << "Hiba: Nincs ilyen ID-ju kigyod!\n";
                continue;
            }
            if (activeSnake->isAnomaly) {
                std::cout << "Hiba: Ez a hernyo ANOMALIA (Y-alak) allapotban van! Ezt gyogyitani kell majd.\n";
                continue;
            }
            if (activeSnake->getLength() == 1) {
                std::cout << "Hiba: 1 hosszu kigyo nem mozoghat!\n";
                continue;
            }

            // 2. FEJ KIVALASZTASA
            std::vector<int> validHeads = activeSnake->getValidHeads();
            int selectedHead = validHeads[0];

            if (validHeads.size() > 1) {
                std::cout << "Valaszthato fejek ehhez a kigyohoz: ";
                for (int h : validHeads) std::cout << h << " ";
                std::cout << "\nMelyik FEJJEL szeretnel lepni? ";
                if (!(std::cin >> selectedHead)) { clearCin(); continue; }

                if (std::find(validHeads.begin(), validHeads.end(), selectedHead) == validHeads.end()) {
                    std::cout << "Hibas fej valasztas!\n";
                    continue;
                }
            } else {
                std::cout << ">> Automatikusan kivalasztott FEJ: " << selectedHead << "\n";
            }

            // 3. NYAK KIVALASZTASA
            std::vector<int> validNecks = activeSnake->getValidNecks(selectedHead);
            int selectedNeck = validNecks[0];

            if (validNecks.size() > 1) {
                std::cout << "Tobb lehetseges fonal (nyak) is tartozik ehhez a fejhez: ";
                for (int n : validNecks) std::cout << n << " ";
                std::cout << "\nMelyik legyen a NYAK? ";
                if (!(std::cin >> selectedNeck)) { clearCin(); continue; }

                if (std::find(validNecks.begin(), validNecks.end(), selectedNeck) == validNecks.end()) {
                    std::cout << "Hibas nyak valasztas!\n";
                    continue;
                }
            } else {
                std::cout << ">> Automatikusan kivalasztott NYAK: " << selectedNeck << "\n";
            }

            // 4. FAROK KIVALASZTASA
            std::vector<int> validTails = activeSnake->getValidTails(selectedHead, selectedNeck);
            int selectedTail = validTails[0];

            if (validTails.size() > 1) {
                std::cout << "Tobb lehetseges farok is tartozik ehhez a fonalhoz: ";
                for (int t : validTails) std::cout << t << " ";
                std::cout << "\nMelyik legyen a FAROK ami felhuzodik mozgasnal? ";
                if (!(std::cin >> selectedTail)) { clearCin(); continue; }

                if (std::find(validTails.begin(), validTails.end(), selectedTail) == validTails.end()) {
                    std::cout << "Hibas farok valasztas!\n";
                    continue;
                }
            } else {
                std::cout << ">> Automatikusan kivalasztott FAROK: " << selectedTail << "\n";
            }

            // Anatomia veglegesitese a kigyon belul
            activeSnake->lockPhysicalAnatomy(selectedHead, selectedNeck, selectedTail);

            // 5. CELMEZO BEKERESE ES MOZGAS VEGREHAJTASA
            std::cout << "\nHova szeretnel lepni/biccenteni a " << selectedHead << "-es fejjel? (0 kilep): ";
            int targetTile;
            if (!(std::cin >> targetTile)) { clearCin(); continue; }
            if (targetTile == 0) { game.currentPhase = GamePhase::GameOver; break; }

            bool success = game.processMovement(selectedHead, targetTile, currentPlayer);

            if (success) {
                validMove = true;
                std::cout << ">> SIKERES LEPES!\n";
            } else {
                std::cout << ">> Kerek egy uj, szabalyos lepest!\n\n";
            }
        }

        if (game.currentPhase == GamePhase::GameOver) break;

        // Korvaltas a sikeres lepes utan
        currentPlayer = (currentPlayer == Player::Player1) ? Player::Player2 : Player::Player1;
        moveTurnCount++;


        Winner currentWinner = game.checkGameOver();
        if (currentWinner != Winner::None) {
            std::cout << "\n=======================================================\n";
            std::cout << ">>> JATEK VEGE! <<<\n";

            if (currentWinner == Winner::Player1) {
                std::cout << "GYOZTES: Jatekos 1 (FEHER)!\n";
            } else if (currentWinner == Winner::Player2) {
                std::cout << "GYOZTES: Jatekos 2 (FEKETE)!\n";
            } else {
                std::cout << "EREDMENY: DONTETLEN!\n";
            }
            std::cout << "=======================================================\n";
            game.currentPhase = GamePhase::GameOver;
            break;
        }
    }

    std::cout << "\nJatek kilep.\n";
    return 0;
}
