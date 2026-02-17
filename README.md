This project uses a level-by-level breadth-first search (BFS) to crawl the graph.

Instead of using a queue, the program stores nodes in vectors by level.
Each level is fully expanded before moving to the next level.

A visited set is used to make sure nodes are not revisited and to prevent cycles.

Sequential Version

The sequential version expands nodes one at a time.
It still follows the same level-by-level structure, but everything runs in a single thread.

Parallel Version

The parallel version expands nodes at the same level concurrently.

How o run: 
make 
then: 
./level_client "Tom Hanks" 3
./level_client_seq "Tom Hanks" 3

