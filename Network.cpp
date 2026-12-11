#include "Network.h"
#include <iostream>

// ===================== GIVEN HELPERS (do not change) =====================

// Reads the next line that is not blank.
// Spaces at the start of the line are removed.
// Returns false when the file has no more lines.
bool Network::nextLine(std::ifstream& in, std::string& line) {
    std::string raw;
    while (std::getline(in, raw)) {
        int start = 0;
        while (start < (int)raw.size() && (raw[start] == ' ' || raw[start] == '\t')) {
            start++;
        }
        line = raw.substr(start);
        // Files saved on Windows can end each line with an extra '\r'.
        if (!line.empty() && line[line.size() - 1] == '\r') {
            line = line.substr(0, line.size() - 1);
        }
        if (!line.empty()) {
            return true;
        }
    }
    return false;
}

// Splits a line at its first space.
// splitFirst("FRIENDS Ava Ben", first, rest) gives first = "FRIENDS", rest = "Ava Ben".
// If there is no space, rest is "".
void Network::splitFirst(const std::string& line, std::string& first, std::string& rest) const {
    int space = (int)line.find(' ');
    if (space < 0) {
        first = line;
        rest = "";
        return;
    }
    first = line.substr(0, space);
    rest = line.substr(space + 1);
}

// The vertex number for name, or -1 if name is not in the network.
// Uses count and at, not [], because [] would ADD name if it is missing.
int Network::indexOf(const std::string& name) const {
    if (index_.count(name) == 0) {
        return -1;
    }
    return index_.at(name);
}

// ===================== SETUP =====================

// TODO 6: make people_ an array of MAX_PEOPLE pointers, all nullptr.
// graph_ needs room for MAX_PEOPLE vertices.
Network::Network() : people_(nullptr), graph_(MAX_PEOPLE) {
    people_ = new Person*[MAX_PEOPLE]();
}

// TODO 7: free every Person and the people_ array.
// (graph_ and index_ clean up after themselves.)
Network::~Network() {
    for (int i = 0; i < MAX_PEOPLE; i++) {
        delete people_[i];
    }

    delete[] people_;
}

// TODO 8: open the network file and build the network.
//   The file has two kinds of lines:
//     PERSON <name> <bio>     name is one word. bio is the rest of the line.
//     FRIENDS <name> <name>
//   - If the file will not open, print exactly:
//       Error: could not open file <fileName>
//   - For PERSON: if the name is already in the network, print exactly:
//       Error: <name> is listed twice.
//     Otherwise add a vertex, make the Person, and store name -> vertex in index_.
//   - For FRIENDS: if either name is not in the network, print exactly:
//       Error: <name> is not in the network.
//     If the friendship is to yourself or is listed twice, print exactly:
//       Error: bad friendship <name> <name>.
//   - Any other line: print exactly:
//       Error: unknown line: <line>
//   - Return false right after printing any error. Return true at the end.
bool Network::load(const std::string& fileName) {
    std::ifstream file(fileName);
    std::string line;

    if (!file.is_open()) {
        std::cout << "Error: could not open file " << fileName << std::endl;
        return false;
    }

    while (nextLine(file, line)) {
        std::string first;
        std::string rest;
        splitFirst(line, first, rest);

        if (first == "PERSON") {
            std::string name;
            std::string bio;
            splitFirst(rest, name, bio);

            if (indexOf(name) != -1) {
                std::cout << "Error: " << name << " is listed twice." << std::endl;
                return false;
            }

            int vert = graph_.addVertex();

            if (vert < 0) {
                std::cout << "Error: Graph is full." << std::endl;
                return false;
            }
            people_[vert] = new Person(name, bio);

            index_[name] = vert;

        } else if (first == "FRIENDS") {
            std::string name1;
            std::string name2;
            splitFirst(rest, name1, name2);
            int iName1 = indexOf(name1);
            int iName2 = indexOf(name2);

            if (iName1 == -1) {
                std::cout << "Error: " << name1 << " is not in the network." << std::endl;
                return false;
            }
            if (iName2 == -1) {
                std::cout << "Error: " << name2 << " is not in the network." << std::endl;
                return false;
            }
            if (iName1 == iName2 || graph_.hasEdge(iName1, iName2)) {
                std::cout << "Error: bad friendship " << name1 << " " << name2 << "." << std::endl;
                return false;
            }

            graph_.addEdge(iName1, iName2);

        } else {
            std::cout << "Error: unknown line: " << line << std::endl;
            return false;
        }
    }

    return true;
}

// ===================== SEARCHING =====================

// TODO 9: breadth-first search from start.
//   When it finishes:
//     dist[v]   is the fewest friendships from start to v, or -1 if v cannot be reached.
//     parent[v] is the vertex BFS came from to reach v, or -1 for start and unreached vertices.
//   - Use Queue<int>. enqueue(new int(v)). Every pointer you dequeue, you delete.
//   - Visit neighbors in the order neighbors() gives them.
void Network::bfs(int start, int* parent, int* dist) const {
   for (int i = 0; i < graph_.numVertices(); i++) {
       dist[i] = -1;
       parent[i] = -1;
   }
    dist[start] = 0;

    Queue<int> queue;

    queue.enqueue(new int(start));

    int curr;
    while (!queue.isEmpty()) {
        int* val = queue.dequeue();
        curr = *val;
        delete val;

        Node<int>* currNode = graph_.neighbors(curr);
        while (currNode != nullptr) {
            int friendV = *currNode->data;
            if (dist[friendV] == -1) {
                dist[friendV] = dist[curr] + 1;
                parent[friendV] = curr;
                queue.enqueue(new int(friendV));
            }
            currNode = currNode->next;
        }
    }
}

// TODO 10: print how a and b are connected.
//   - If a name is not in the network, print exactly (check a first):
//       Error: <name> is not in the network.
//   - If a and b are the same person, print exactly:
//       That is the same person.
//   - If there is no path, print exactly:
//       <a> and <b> are not connected.
//   - Otherwise print exactly two lines:
//       Degrees of separation: <d>
//       Path: <a> -> <name> -> ... -> <b>
//   Hint: parent[] walks the path BACKWARD, from b to a.
void Network::degreesOfSeparation(const std::string& a, const std::string& b) const {

    int indexA = indexOf(a);
    int indexB = indexOf(b);

    if (indexA == -1) {
        std::cout << "Error: " << a << " is not in the network." << std::endl;
        return;
    }
    if (indexB == -1) {
        std::cout << "Error: " << b << " is not in the network." << std::endl;
        return;
    }
    if (indexA == indexB) {
        std::cout << "That is the same person." << std::endl;
        return;
    }

    int* dist = new int[graph_.numVertices()];
    int* parent = new int[graph_.numVertices()];

    bfs(indexA, parent, dist);

    if (dist[indexB] == -1) {
        std::cout << a << " and " << b << " are not connected." << std::endl;
    } else {
        int* path = new int[dist[indexB] + 1];
        std::cout << "Degrees of separation: " << dist[indexB] << std::endl;
        std::cout << "Path: ";

        int index = indexB;
        for (int i = dist[indexB]; i >= 0; i--) {
            path[i] = index;
            index = parent[index];
        }

        for (int i = 0; i <= dist[indexB]; i++) {
            if (i > 0) {
                std::cout << " -> ";
            }
            std::cout << people_[path[i]]->getName();
        }
        std::cout << std::endl;

        delete[] path;
    }

    delete[] dist;
    delete[] parent;

}

// TODO 11: suggest new friends for name: friends of friends who are not
// already friends with name, and are not name.
//   - If name is not in the network, print exactly:
//       Error: <name> is not in the network.
//   - Otherwise print:
//       Friend suggestions for <name>:
//     then one line per suggestion, in vertex order (the order people appear in the file):
//         <suggestion> (<k> mutual)
//     where k is how many friends they share with name.
//     If there are none, print:
//         (none)
void Network::suggestFriends(const std::string& name) const {
    int index = indexOf(name);
    if (index == -1) {
        std::cout << "Error: " << name << " is not in the network." << std::endl;
        return;
    }

    int* mutual = new int[graph_.numVertices()]();

    Node<int>* curr = graph_.neighbors(index);

    while (curr != nullptr) {
        int c = *curr->data;

        Node<int>* currNode = graph_.neighbors(c);
        while (currNode != nullptr) {
            int d = *currNode->data;
            if (d != index) {
                mutual[d]++;
            }
            currNode = currNode->next;
        }
        curr = curr->next;
    }

    std::cout << "Friend suggestions for " << name << ":" << std::endl;

    bool hasMutual = false;
    for (int i = 0; i < graph_.numVertices(); i++) {
        if (i != index && mutual[i] > 0 && !graph_.hasEdge(index, i)) {
            std::cout << "  " << people_[i]->getName() << " (" << mutual[i] << " mutual)" << std::endl;

            hasMutual = true;
        }
    }
    if (!hasMutual) {
        std::cout << "  (none)" << std::endl;
    }

    delete[] mutual;
}

// ===================== GROUPS =====================

// TODO 12: depth-first search. Give v and everyone reachable from v the same groupNumber.
//   - Must be recursive.
//   - group[w] is 0 if w has not been given a group yet.
void Network::markGroup(int v, int* group, int groupNumber) const {
    if (group[v] != 0) {
        return;
    }
    group[v] = groupNumber;
    Node<int>* curr = graph_.neighbors(v);
    while (curr != nullptr) {
        markGroup(*curr->data, group, groupNumber);
        curr = curr->next;
    }
}

// TODO 13: print every friend group.
//   - Groups are numbered 1, 2, 3, ... Start a new group at the first person,
//     in vertex order, who does not have a group yet.
//   - Print exactly:
//       Friend groups: <count>
//     then one line per group:
//       Group <g> (<size>): <name>, <name>, ...
//     with names in vertex order.
void Network::friendGroups() const {
    int n = graph_.numVertices();
    int* group = new int[n]();
    int count = 0;

    for (int i = 0; i < n; i++) {
        if (group[i] == 0) {
            count ++;
            markGroup(i, group, count);
        }
    }

    std::cout << "Friend groups: " << count << std::endl;

    for (int i = 1; i <= count; i++) {
        int size = 0;
        for (int j = 0; j < n; j++) {
            if (group[j] == i) {
                size++;
            }
        }

        std::cout << "Group " << i << " (" << size << "): ";

        bool first = true;
        for (int j = 0; j < n; j++) {
            if (group[j] == i) {
                if (!first) {
                    std::cout << ", ";
                }
                std::cout << people_[j]->getName();
                first = false;
            }
        }
        std::cout << std::endl;
    }
    delete[] group;
}

// ===================== STATS =====================

// GIVEN. Uses your Graph.
void Network::printStats() const {
    int n = graph_.numVertices();
    std::cout << "People: " << n << std::endl;
    std::cout << "Friendships: " << graph_.numEdges() << std::endl;
    int best = -1;
    for (int v = 0; v < n; v++) {
        if (best == -1 || graph_.degree(v) > graph_.degree(best)) {
            best = v;
        }
    }
    if (best != -1) {
        std::cout << "Most friends: " << *people_[best] << " with " << graph_.degree(best) << std::endl;
    }
    std::cout << "Names in index: " << index_.size() << std::endl;
}

// EXTRA CREDIT. Replace the line below. See the assignment PDF, Section 9.
void Network::hashReport() const {
    std::cout << "Extra credit not done." << std::endl;
}
