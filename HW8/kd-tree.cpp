#include <algorithm>
#include <vector>
#include <cmath>
#include <iostream>
#include <cstdlib>
#include <ctime>
using namespace std;

// Type aliases
using Point = vector<double>;
using PointList = vector<Point>;

// Calculate Euclidean Distance
double distance(const Point& a, const Point& b) {
    double sum = 0;
    for (int i = 0; i < a.size(); i++) { // allow k dimensions
        double difference = a[i] - b[i];
        sum += difference * difference;
    }
    return sqrt(sum);
}

struct Node {
    Point point; // Store point coordinates
    Node *left = nullptr; // Store left child
    Node *right = nullptr; // Store right child

    // Constructor 
    Node(Point p) {
        point = p;
    }

    // Recursive Destructor
    ~Node() {
        delete left;
        delete right;
    }
};

class KDTree {
private:
    Node* root = nullptr; // Init empty tree
    int k = 0; // num of dimensions

    // Recursively build tree
    Node* buildRecursive(PointList points, int depth) {
        // Base case (stop if no points remain)
        if (points.empty()) {
            return nullptr; 
        }

        // Use mod to determine dimension to split along
        int axis = depth % k;

        // Take which axis we're currently comparing
        auto compare = [axis](const Point& a, const Point& b) { 
            return a[axis] < b[axis]; // True if a should come before b
        };

        // Sort points
        sort(points.begin(), points.end(), compare);

        // Find median point index
        int median = points.size() / 2;

        // Allocate node (w/ constructor) containing median point
        Node* node = new Node(points[median]);

        // Create empty vectors for left and right subtrees
        PointList leftPoints;
        PointList rightPoints;

        // Put all points before median into leftPoints
        for (int i = 0; i < median; i++) {
            leftPoints.push_back(points[i]); // add points
        }

        // Put all points after median into rightPoints
        for (int i = median + 1; i < points.size(); i++) {
            rightPoints.push_back(points[i]); // add points
        }
        
        // Recursively build subtrees --> left first, then right
        // Return pointer to root
        node->left  = buildRecursive(leftPoints, depth + 1);
        node->right = buildRecursive(rightPoints, depth + 1);
        
        return node; // Return pointer to root of completed subtree
    }

    /**
     * Recursively find nearest neighbor
     *  Calc distance btwn current node and query
     *  Update closest point found so far
     *  Determine which subtree is more promising 
     *      Recursively search that subtree
     *  Backtrack and determine if the other subtree needs to be searched
     */
    Node* nearestRecursive(Node* node, const Point& query, int depth, Node* best) { 
        // Base case, stop searching when we reach nonexistent child
        // Return closest node found
        if (node == nullptr) {
            return best; 
        }

        // Distance of query to current node
        double distNode = distance(node->point, query);
        
        // Distance of query to prev best node
        double distBest = distance(best->point, query);

        if (distNode < distBest) {
            best = node; // If closer, update best pointer
        }

        // Determine which side query is on
        // Use mod to determine dimension to split along
        int axis = depth % k;

        // Determine which side of splitting boundary query is on
            // neg = left, pos = right
            // magnitude = how far away
        double difference = query[axis] - node->point[axis];

        // Init near and far pointers (assuming query is on left)
        Node* near = node->left; // Pointer to subtree to search first
        Node* far = node->right; // Opposite subtree we might search later

        // Check which side actually contains query
        // If difference is positive or 0, switch pointers to search right tree first
        if (difference >= 0) {
            near = node->right;
            far = node->left;
        }

        // Search nearest subtree first and return best node found
        best = nearestRecursive(near, query, depth + 1, best);

        // Check if the distance to the splitting boundary is < the distance to the current best point
        if (abs(difference) < distance(best->point, query)) {
            // Closer point could exist in far subtree
            // Recursively search it and update best
            best = nearestRecursive(far, query, depth + 1, best);
        }

        // Return closest node found
        return best;
    }

public:
    // Delete tree
    ~KDTree() {
        delete root;
    }

    // Build KD Tree
    void build(PointList points) {
        k = points[0].size(); // Access first point & determine number of dimensions
        root = buildRecursive(points, 0); // Start constructing from depth 0
    }

    // Find nearest neighbor
    Point nearestNeighbor(const Point& query) {
        // Start searching at root
        Node* best = nearestRecursive(root, query, 0, root);
        return best->point; // Return closest node
    }
};

/**
 * Brute Force
 */
Point bruteForce(const PointList& points, const Point& query) {
    Point best = points[0];
    double bestDistance = distance(best, query);

    for (int i = 1; i < points.size(); i++) {
        double currentDistance = distance(points[i], query);

        if (currentDistance < bestDistance) {
            best = points[i];
            bestDistance = currentDistance;
        }
    }

    return best;
}


/**
 * Benchmarking
 */
// Random Num Generator 
PointList generatePoints(int k, int numPoints) {
    PointList points(numPoints, Point(k));
    for (int i = 0; i < numPoints; i++) {
        for (int j = 0; j < k; j++) {
            points[i][j] = rand() / double(RAND_MAX);
        }
    }
    return points;
}

struct ExperimentResult {
    double buildTime;
    double kdTime;
    double bruteTime;
};

/**
 * Benchmark [KDTree] against brute force nearest neighbor.
 * 1000 test points will be generated to test against the training
 * points.
 *
 * @param k: the dimensionality of the dataset to create
 * @param numPoints: the number of points to use to match against
 *   (1000 test points will be used)
 * @return the triple of [Duration] objects where the first specifies
 * the time to build the tree, the second specifies the time it takes
 * to query the tree with 1,000 points, and the third is the time it
 * takes to find the nearest neighbor to these points using the brute
 * force approach.
 */
ExperimentResult runExperiment(int k, int numPoints) {
    PointList points = generatePoints(k, numPoints);
    PointList queries = generatePoints(k, 1000);

    KDTree tree;
    volatile double result;

    // Build KDTree
    auto t1 = clock();
    tree.build(points);

    // KDTree search
    auto t2 = clock();
    for (int i = 0; i < 1000; i++) {
        result = tree.nearestNeighbor(queries[i])[0];
    }

    // Brute force search
    auto t3 = clock();
    for (int i = 0; i < 1000; i++) {
        result = bruteForce(points, queries[i])[0];
    }

    auto t4 = clock();

    // Return times in seconds
    return {
        double(t2 - t1) / CLOCKS_PER_SEC,
        double(t3 - t2) / CLOCKS_PER_SEC,
        double(t4 - t3) / CLOCKS_PER_SEC
    };
}

int main() {
    cout << "k, n, buildTime, kdTime, bruteTime" << endl;
    for (int k : {2, 7, 15, 24}) {
        for (int n : {10, 100, 1000, 10000}) {
            ExperimentResult result = runExperiment(k, n);

            cout << k << ", "
                 << n << ", "
                 << result.buildTime << ", "
                 << result.kdTime << ", "
                 << result.bruteTime << endl;
        }
    }
}
