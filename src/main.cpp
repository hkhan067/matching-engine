#include <iostream>
#include <queue>
#include <vector>

#include "OrderBook.h"

int randomAdvancedHopcroftKarpDemo()
{
    // Hopcroft-Karp finds the maximum number of pairings between two groups
    // when each item on the left can only connect to certain items on the right.
    // It is faster than trying one augmenting path at a time because each BFS
    // builds layers of shortest paths, then DFS pushes many matches through
    // those layers in the same round.
    const int leftCount = 4;
    const int rightCount = 4;
    const std::vector<std::vector<int>> graph = {
        {0, 1},
        {0, 2},
        {1, 3},
        {2}
    };

    std::vector<int> leftMatch(leftCount, -1);
    std::vector<int> rightMatch(rightCount, -1);
    std::vector<int> distance(leftCount, 0);

    auto buildLayerGraph = [&]() {
        std::queue<int> bfsQueue;
        bool foundFreeRightNode = false;

        for (int left = 0; left < leftCount; ++left) {
            if (leftMatch[left] == -1) {
                distance[left] = 0;
                bfsQueue.push(left);
            } else {
                distance[left] = -1;
            }
        }

        while (!bfsQueue.empty()) {
            const int left = bfsQueue.front();
            bfsQueue.pop();

            for (const int right : graph[left]) {
                const int nextLeft = rightMatch[right];

                if (nextLeft == -1) {
                    foundFreeRightNode = true;
                } else if (distance[nextLeft] == -1) {
                    distance[nextLeft] = distance[left] + 1;
                    bfsQueue.push(nextLeft);
                }
            }
        }

        return foundFreeRightNode;
    };

    auto findAugmentingPath = [&](auto&& self, const int left) -> bool {
        for (const int right : graph[left]) {
            const int nextLeft = rightMatch[right];

            if (nextLeft == -1 ||
                (distance[nextLeft] == distance[left] + 1 && self(self, nextLeft))) {
                leftMatch[left] = right;
                rightMatch[right] = left;
                return true;
            }
        }

        distance[left] = -1;
        return false;
    };

    int maxMatching = 0;
    while (buildLayerGraph()) {
        for (int left = 0; left < leftCount; ++left) {
            if (leftMatch[left] == -1 && findAugmentingPath(findAugmentingPath, left)) {
                ++maxMatching;
            }
        }
    }

    return maxMatching;
}

int main()
{
    std::cout << "Hello World!" << std::endl;
    std::cout << "Random advanced algorithm matched "
              << randomAdvancedHopcroftKarpDemo()
              << " pairs." << std::endl;

    thug();

    return 0;
}
