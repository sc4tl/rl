// Characterization tests for the unmodified Tetris code in cpp-tetris/Tetris.
// They pin down the behaviour an RL adapter has to deal with (see LEARNING_LOG.md).
#include <catch2/catch_test_macros.hpp>

#include <vector>

#include "Boardgame.h"
#include "PieceFactory.h"
#include "Pile.h"

TEST_CASE("Tetris: a piece locks only on the second blocked move down (lock delay)") {
    Boardgame board{10, 20};
    board.nextPiece();
    const int id = board.getPiece().getId();

    while (board.movePieceDown()) {}  // first blocked move: piece rests but is not locked
    CHECK(board.getPiece().getId() == id);

    board.movePieceDown();  // second blocked move: locks and spawns the next piece
    CHECK(board.getPiece().getId() != id);

    const auto rows = board.getPile().getPile();
    bool bottom_row_used = false;
    for (int cell : rows.back()) bottom_row_used |= (cell > 0);
    CHECK(bottom_row_used);
}

TEST_CASE("Tetris: game over is signalled by PlaceException when a piece locks above the top") {
    Boardgame board{10, 20};
    board.nextPiece();
    // Only moving down stacks every piece in the spawn column until it overflows.
    auto drop_forever = [&] {
        for (int i = 0; i < 10'000; ++i) board.movePieceDown();
    };
    CHECK_THROWS_AS(drop_forever(), PlaceException);
}

TEST_CASE("Tetris: Pile::checkRows removes full rows and returns how many") {
    PieceFactory factory;
    Pile pile{4, 4};
    Piece bar = factory.getPiece(Shape::I, 1, 0, 2);  // vertical I in column 1 of its 4x4 box
    bar.rotate();                                      // clockwise: horizontal in row 1 of the box
    pile.addPiece(bar);                                // box at y=2, so board row 3 (bottom)
    CHECK(pile.getPile()[3] == std::vector<int>{1, 1, 1, 1});
    CHECK(pile.checkRows() == 1);
    CHECK(pile.getPile()[3] == std::vector<int>{0, 0, 0, 0});
}
