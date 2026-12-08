# K-D Tree vs. Brute Force Nearest Neighbor Search

### Experiment
For benchmarking, I generated random datasets of varying dimensionalities (2, 7, 15, and 24) and sizes (10, 100, 1,000, and 10,000 points). 
For each combination, I measured tree construction and search times with 1000 identical queries for my Brute Force and KD-Tree implementation.

### Results and Conclusion
Comparing the two implementations was surprising. For 10,000 2-D points, the K-D tree was 27x faster than brute force. For 7-D, the K-D tree was only faster than brute force at 10,000 points. Finally, for 15 and 24 dimensions, brute force was consistently faster.

Overall, it seems that K-D trees are better for large, low-dimensional datasets, while brute force is better for small or high-dimensional datasets. It seems that increasing k makes branch pruning less effective. 