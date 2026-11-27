/* P15 - INFLUENCE PULSE
 *  Social Network Influence and Community Analysis Tool
 *  One-file C17 project using Win32 API + GDI only.
 *  DAA MODULES (Ctrl+F the section name):
 *    - Dijkstra          : most likely influence path
 *    - Merge Sort        : influencer ranking (also sorts Kruskal edges)
 *    - Kruskal + DSU     : community detection
 *    - 0/1 Knapsack      : campaign planning
 *    - Ford-Fulkerson    : capacity and bottleneck (max flow / min cut)
 *    - KMP               : post / hashtag search
 *    - Huffman Coding    : text compression
 *  Two scenarios (Normal / Viral Shock) use the SAME users but
 *  DIFFERENT relationship data. Every result on screen is
 *  recalculated from the active graph and the user's input.
 *  Compile: gcc -std=c11 -Wall -Wextra -Wpedantic P15_Influence_Pulse.c -o P15_Influence_Pulse.exe -mwindows -lgdi32 -lm
 */ 
#define WINVER 0x0601
#define _WIN32_WINNT 0x0601
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <math.h>
/* SECTION 1: CONSTANTS AND STRUCTURES */
#define MAX_USERS 10
#define MAX_EDGES 40
#define MAX_PAIRS 45          /* MAX_USERS * (MAX_USERS - 1) / 2 */
#define MIN_BUDGET 1
#define MAX_BUDGET 40
#define MAX_TEXT 200          /* longest post / compression text */
#define MAX_PATTERN 30        /* longest search pattern */
#define WIN_W 1280
#define WIN_H 800
/* Layout (all in pixels) */
#define HEADER_H   84
#define STATUS_Y   764
#define SIDEBAR_W  236
#define CANVAS_L   248
#define CANVAS_T   96
#define CANVAS_R   944
#define CANVAS_B   752
#define PANEL_L    956
#define PANEL_T    96
#define PANEL_R    1268
#define PANEL_B    752
#define PX0        976        /* inner left edge of right panel  */
#define PX1        1248       /* inner right edge of right panel */
/* Colors */
#define NO_COLOR        ((COLORREF)0xFFFFFFFFu)
#define COL_BG          RGB(10, 15, 24)
#define COL_HEADER_TOP  RGB(20, 31, 47)
#define COL_HEADER_BOT  RGB(13, 20, 31)
#define COL_SIDEBAR     RGB(13, 20, 31)
#define COL_CANVAS      RGB(12, 19, 29)
#define COL_PANEL       RGB(17, 26, 39)
#define COL_CARD        RGB(24, 36, 52)
#define COL_CARD_HI     RGB(32, 47, 67)
#define COL_LINE        RGB(35, 50, 69)
#define COL_EDIT_BG     RGB(15, 23, 35)
#define COL_TEXT        RGB(238, 243, 248)
#define COL_MUTED       RGB(132, 148, 166)
#define COL_DARK_TEXT   RGB(8, 22, 28)
#define COL_TEAL        RGB(45, 212, 191)
#define COL_BLUE        RGB(96, 165, 250)
#define COL_AMBER       RGB(245, 181, 66)
#define COL_RED         RGB(239, 100, 100)
#define COL_SHOCK       RGB(244, 114, 128)
#define COL_NODE        RGB(27, 40, 58)
#define COL_NODE_BORDER RGB(74, 108, 150)
#define COL_DIM_NODE    RGB(19, 28, 40)
#define COL_DIM_BORDER  RGB(41, 54, 70)
#define COL_DIM_TEXT    RGB(76, 90, 106)
#define COL_SHADOW      RGB(7, 11, 18)
#define COL_EDGE_WEAK   RGB(44, 59, 80)
#define COL_EDGE_STRONG RGB(64, 176, 172)
#define COL_EDGE_DIM    RGB(27, 38, 53)
#define COL_RING        RGB(20, 30, 43)
/* Social network */
typedef struct
{
    char name[24];
    int promotion_cost;
    int x;                    /* position on the network canvas */
    int y;
} User;
typedef struct
{
    int from;
    int to;
    double probability;       /* 0 < probability <= 1 */
} Edge;
/* One item for Merge Sort: an id plus the value we sort by. */
typedef struct
{
    int id;
    double value;
} SortItem;
/* Screens (sidebar entries) */
#define SCREEN_COUNT 8
typedef enum
{
    SCREEN_OVERVIEW = 0,
    SCREEN_PATH,
    SCREEN_RANKING,
    SCREEN_COMMUNITIES,
    SCREEN_CAMPAIGN,
    SCREEN_CAPACITY,
    SCREEN_SEARCH,
    SCREEN_COMPRESSION
} Screen;
/* Clickable button ids */
enum
{
    BTN_NAV_FIRST = 100,                  /* 100..107 sidebar items */
    BTN_SCENARIO_NORMAL = 200,
    BTN_SCENARIO_SHOCK,
    BTN_K_MINUS,
    BTN_K_PLUS,
    BTN_BUDGET_MINUS,
    BTN_BUDGET_PLUS,
    BTN_PATH_RESET,
    BTN_FLOW_RESET,
    BTN_ANALYZE,
    BTN_SAMPLE_POST,
    BTN_COMPRESS,
    BTN_SAMPLE_TEXT
};
#define ID_EDIT_POST      301
#define ID_EDIT_PATTERN   302
#define ID_EDIT_COMPRESS  303
/* SECTION 2: NETWORK DATA */
/* The same 9 users appear in both scenarios.
 * Only the relationships (and their probabilities) change.
 * This is demonstration DATA - every algorithm result is calculated.
 */
static User users[MAX_USERS] =
{
    {"Alice", 3, 361, 235},
    {"Bob",   2, 596, 190},
    {"Carol", 4, 831, 245},
    {"David", 3, 831, 455},
    {"Emma",  5, 596, 385},
    {"Frank", 2, 361, 455},
    {"Grace", 4, 361, 650},
    {"Henry", 3, 581, 595},
    {"Iris",  2, 831, 650}
};
static const int user_count = 9;
/* NORMAL NETWORK: everyday influence probabilities. */
static Edge normal_edges[MAX_EDGES] =
{
    {0, 1, 0.82}, {0, 2, 0.55},
    {1, 2, 0.72}, {1, 4, 0.50},
    {2, 0, 0.65}, {2, 3, 0.28},
    {3, 4, 0.80}, {3, 6, 0.38},
    {4, 3, 0.70}, {4, 5, 0.60},
    {5, 3, 0.68}, {5, 7, 0.44},
    {6, 7, 0.90}, {6, 3, 0.35},
    {7, 6, 0.75}, {7, 8, 0.88},
    {8, 6, 0.70}
};
static const int normal_edge_count = 17;
/* VIRAL SHOCK: a post goes viral. Several ties become much
 * stronger and brand new cross-network ties appear.
 */
static Edge shock_edges[MAX_EDGES] =
{
    {0, 1, 0.82}, {0, 2, 0.55}, {0, 4, 0.92},
    {1, 2, 0.72}, {1, 4, 0.86}, {1, 5, 0.76},
    {2, 0, 0.65}, {2, 3, 0.78},
    {3, 4, 0.84}, {3, 6, 0.73}, {3, 7, 0.81},
    {4, 3, 0.70}, {4, 5, 0.89}, {4, 6, 0.93},
    {5, 3, 0.68}, {5, 6, 0.87}, {5, 7, 0.80},
    {6, 7, 0.90}, {6, 8, 0.78}, {6, 3, 0.62},
    {7, 6, 0.75}, {7, 8, 0.88},
    {8, 6, 0.70}
};
static const int shock_edge_count = 23;
/* The graph every algorithm reads. Switched by the scenario button. */
static Edge *active_edges = normal_edges;
static int active_edge_count = 17;
/* SECTION 3: GRAPH HELPERS */
static int shock_mode = 0;    /* 0 = Normal Network, 1 = Viral Shock */
static void activate_current_scenario(void)
{
    if (shock_mode)
    {
        active_edges = shock_edges;
        active_edge_count = shock_edge_count;
    }
    else
    {
        active_edges = normal_edges;
        active_edge_count = normal_edge_count;
    }
}
static int count_outgoing_edges(int user)
{
    int count = 0;
    int i;
    for (i = 0; i < active_edge_count; i++)
    {
        if (active_edges[i].from == user)
        {
            count++;
        }
    }
    return count;
}
static int count_incoming_edges(int user)
{
    int count = 0;
    int i;
    for (i = 0; i < active_edge_count; i++)
    {
        if (active_edges[i].to == user)
        {
            count++;
        }
    }
    return count;
}
/* Influence score = sum of outgoing probabilities. */
static double direct_influence_score(int user)
{
    double score = 0.0;
    int i;
    for (i = 0; i < active_edge_count; i++)
    {
        if (active_edges[i].from == user)
        {
            score += active_edges[i].probability;
        }
    }
    return score;
}
/* Probability of the direct relationship from -> to (0 if none). */
static double edge_probability(int from, int to)
{
    int i;
    for (i = 0; i < active_edge_count; i++)
    {
        if (active_edges[i].from == from && active_edges[i].to == to)
        {
            return active_edges[i].probability;
        }
    }
    return 0.0;
}
static int users_are_connected(int a, int b)
{
    return edge_probability(a, b) > 0.0 || edge_probability(b, a) > 0.0;
}
/* In Viral Shock: is this edge new or stronger than in Normal? */
static int edge_changed_in_shock(int edge_index)
{
    double normal_p = 0.0;
    int i;
    if (!shock_mode)
    {
        return 0;
    }
    for (i = 0; i < normal_edge_count; i++)
    {
        if (normal_edges[i].from == active_edges[edge_index].from &&
            normal_edges[i].to == active_edges[edge_index].to)
        {
            normal_p = normal_edges[i].probability;
        }
    }
    return active_edges[edge_index].probability > normal_p + 0.001;
}
static double average_strength(void)
{
    double total = 0.0;
    int i;
    for (i = 0; i < active_edge_count; i++)
    {
        total += active_edges[i].probability;
    }
    return active_edge_count > 0 ? total / active_edge_count : 0.0;
}
static double network_density(void)
{
    return (double)active_edge_count /
           (double)(user_count * (user_count - 1));
}
static int strong_edge_count(void)
{
    int count = 0;
    int i;
    for (i = 0; i < active_edge_count; i++)
    {
        if (active_edges[i].probability >= 0.80)
        {
            count++;
        }
    }
    return count;
}
static int strongest_edge_index(void)
{
    int best = 0;
    int i;
    for (i = 1; i < active_edge_count; i++)
    {
        if (active_edges[i].probability > active_edges[best].probability)
        {
            best = i;
        }
    }
    return best;
}
/* SECTION 4: MERGE SORT
   (used for Influencer Ranking, Kruskal edge order, Huffman table)
   Splits the array in half, sorts both halves, then merges them.
   Complexity: O(n log n)
 */
static void merge_parts(SortItem a[], SortItem temp[],
                        int left, int middle, int right, int descending)
{
    int i = left;
    int j = middle + 1;
    int k = left;
    while (i <= middle && j <= right)
    {
        int take_left;
        if (descending)
        {
            take_left = a[i].value >= a[j].value;
        }
        else
        {
            take_left = a[i].value <= a[j].value;
        }
        if (take_left)
        {
            temp[k++] = a[i++];
        }
        else
        {
            temp[k++] = a[j++];
        }
    }
    while (i <= middle)
    {
        temp[k++] = a[i++];
    }
    while (j <= right)
    {
        temp[k++] = a[j++];
    }
    for (i = left; i <= right; i++)
    {
        a[i] = temp[i];
    }
}
static void merge_sort(SortItem a[], SortItem temp[],
                       int left, int right, int descending)
{
    int middle;
    if (left >= right)
    {
        return;
    }
    middle = left + (right - left) / 2;
    merge_sort(a, temp, left, middle, descending);
    merge_sort(a, temp, middle + 1, right, descending);
    merge_parts(a, temp, left, middle, right, descending);
}
/* Influencer ranking */
static SortItem ranking[MAX_USERS];     /* ranking[0] = most influential */
static void rank_influencers(void)
{
    SortItem temp[MAX_USERS];
    int i;
    for (i = 0; i < user_count; i++)
    {
        ranking[i].id = i;
        ranking[i].value = direct_influence_score(i);
    }
    merge_sort(ranking, temp, 0, user_count - 1, 1);
}
/* Rank 1..n of a user (1 = best). */
static int get_user_rank(int user_index)
{
    int i;
    for (i = 0; i < user_count; i++)
    {
        if (ranking[i].id == user_index)
        {
            return i + 1;
        }
    }
    return -1;
}
/* SECTION 5: DIJKSTRA - MOST LIKELY INFLUENCE PATH
   Probabilities MULTIPLY along a route, but Dijkstra ADDS costs.
   So we use:   weight = -log(probability)
   Smallest total weight  =  largest combined probability.
   Complexity (array version): O(V^2 + E)
*/
typedef enum
{
    PATH_IDLE = 0,
    PATH_OK,
    PATH_NO_ROUTE,
    PATH_SAME,
    PATH_INVALID
} PathStatus;
static int path_source = -1;            /* chosen by the user */
static int path_target = -1;
static int path_nodes[MAX_USERS];
static int path_length = 0;
static double path_probability = 0.0;
static int path_relaxations = 0;
static PathStatus path_status = PATH_IDLE;
static void calculate_influence_path(int source, int target)
{
    double distance[MAX_USERS];
    int previous[MAX_USERS];
    int visited[MAX_USERS];
    int reverse_path[MAX_USERS];
    int reverse_length = 0;
    int i;
    int step;
    path_length = 0;
    path_probability = 0.0;
    path_relaxations = 0;
    path_status = PATH_IDLE;
    if (source < 0 || source >= user_count ||
        target < 0 || target >= user_count)
    {
        path_status = PATH_INVALID;
        return;
    }
    if (source == target)
    {
        path_status = PATH_SAME;
        return;
    }
    for (i = 0; i < user_count; i++)
    {
        distance[i] = 1.0e100;
        previous[i] = -1;
        visited[i] = 0;
    }
    distance[source] = 0.0;
    for (step = 0; step < user_count; step++)
    {
        int u = -1;
        double best = 1.0e100;
        /* Pick the closest user not finished yet. */
        for (i = 0; i < user_count; i++)
        {
            if (!visited[i] && distance[i] < best)
            {
                best = distance[i];
                u = i;
            }
        }
        if (u == -1 || u == target)
        {
            break;
        }
        visited[u] = 1;
        /* Relax every outgoing relationship of u. */
        for (i = 0; i < active_edge_count; i++)
        {
            if (active_edges[i].from == u)
            {
                int v = active_edges[i].to;
                double candidate = distance[u] - log(active_edges[i].probability);
                path_relaxations++;
                if (candidate < distance[v])
                {
                    distance[v] = candidate;
                    previous[v] = u;
                }
            }
        }
    }
    if (distance[target] >= 1.0e99)
    {
        path_status = PATH_NO_ROUTE;
        return;
    }
    /* Walk back from target to source using previous[]. */
    {
        int current = target;
        while (current != -1 && reverse_length < MAX_USERS)
        {
            reverse_path[reverse_length++] = current;
            if (current == source)
            {
                break;
            }
            current = previous[current];
        }
    }
    for (i = 0; i < reverse_length; i++)
    {
        path_nodes[i] = reverse_path[reverse_length - 1 - i];
    }
    path_length = reverse_length;
    path_probability = exp(-distance[target]);    /* undo the -log() */
    path_status = PATH_OK;
}
static int node_on_path(int node)
{
    int i;
    if (path_status != PATH_OK)
    {
        return 0;
    }
    for (i = 0; i < path_length; i++)
    {
        if (path_nodes[i] == node)
        {
            return 1;
        }
    }
    return 0;
}
static int edge_on_path(int from, int to)
{
    int i;
    if (path_status != PATH_OK)
    {
        return 0;
    }
    for (i = 0; i < path_length - 1; i++)
    {
        if (path_nodes[i] == from && path_nodes[i + 1] == to)
        {
            return 1;
        }
    }
    return 0;
}
/* SECTION 6: KRUSKAL + DSU - COMMUNITY DETECTION
   distance = 1 - strongest_probability   (strong tie = short distance)
   Kruskal takes the shortest links first and joins two groups with
   a Disjoint Set Union (DSU). Normal Kruskal builds ONE tree; we stop
   as soon as exactly k groups remain. Those groups are communities.
   Complexity: O(E log E)   (edge sort dominates)
*/
#define MIN_COMMUNITIES 2
static int community_k = 3;                  /* chosen by the user */
static int community_of[MAX_USERS];          /* community number per user */
static int community_count = 0;              /* communities actually found */
static int community_merges = 0;             /* links Kruskal accepted     */
static int dsu_find(int parent[], int x)
{
    if (parent[x] != x)
    {
        parent[x] = dsu_find(parent, parent[x]);    /* path compression */
    }
    return parent[x];
}
static void dsu_union(int parent[], int rank[], int a, int b)
{
    int root_a = dsu_find(parent, a);
    int root_b = dsu_find(parent, b);
    if (root_a == root_b)
    {
        return;
    }
    if (rank[root_a] < rank[root_b])
    {
        parent[root_a] = root_b;
    }
    else if (rank[root_a] > rank[root_b])
    {
        parent[root_b] = root_a;
    }
    else
    {
        parent[root_b] = root_a;
        rank[root_a]++;
    }
}
static void detect_communities(void)
{
    int pair_u[MAX_PAIRS];
    int pair_v[MAX_PAIRS];
    SortItem order[MAX_PAIRS];
    SortItem temp[MAX_PAIRS];
    int parent[MAX_USERS];
    int rank[MAX_USERS];
    int pair_count = 0;
    int components;
    int i;
    int j;
    if (community_k < MIN_COMMUNITIES)
    {
        community_k = MIN_COMMUNITIES;
    }
    if (community_k > user_count)
    {
        community_k = user_count;
    }
    /* Step 1: undirected pairs; keep the stronger direction. */
    for (i = 0; i < user_count; i++)
    {
        for (j = i + 1; j < user_count; j++)
        {
            double forward = edge_probability(i, j);
            double backward = edge_probability(j, i);
            double strongest = forward > backward ? forward : backward;
            if (strongest > 0.0)
            {
                pair_u[pair_count] = i;
                pair_v[pair_count] = j;
                order[pair_count].id = pair_count;
                order[pair_count].value = 1.0 - strongest;    /* distance */
                pair_count++;
            }
        }
    }
    /* Step 2: shortest distance first (ascending Merge Sort). */
    if (pair_count > 1)
    {
        merge_sort(order, temp, 0, pair_count - 1, 0);
    }
    /* Step 3: Kruskal with DSU until k groups remain. */
    for (i = 0; i < user_count; i++)
    {
        parent[i] = i;
        rank[i] = 0;
    }
    components = user_count;
    community_merges = 0;
    for (i = 0; i < pair_count && components > community_k; i++)
    {
        int u = pair_u[order[i].id];
        int v = pair_v[order[i].id];
        if (dsu_find(parent, u) != dsu_find(parent, v))
        {
            dsu_union(parent, rank, u, v);
            components--;
            community_merges++;
        }
    }
    /* Step 4: turn DSU roots into community numbers 0, 1, 2, ... */
    {
        int roots[MAX_USERS];
        int root_count = 0;
        for (i = 0; i < user_count; i++)
        {
            int root = dsu_find(parent, i);
            int number = -1;
            for (j = 0; j < root_count; j++)
            {
                if (roots[j] == root)
                {
                    number = j;
                    break;
                }
            }
            if (number == -1)
            {
                roots[root_count] = root;
                number = root_count;
                root_count++;
            }
            community_of[i] = number;
        }
        community_count = root_count;
    }
}
/* SECTION 7: 0/1 KNAPSACK - CAMPAIGN PLANNING
   Each user is one campaign item:
       weight = promotion cost
       value  = influence score * 100 (rounded)
   Goal: maximum total influence without exceeding the budget.
   Each user is either picked (1) or not (0).
   Complexity: O(n * W)   (n users, W budget)
*/
static int campaign_budget = 12;                /* chosen by the user */
static int campaign_value[MAX_USERS];           /* value of each user */
static int campaign_selected[MAX_USERS];        /* 1 = in the campaign */
static int campaign_total_cost = 0;
static int campaign_total_value = 0;
static void plan_campaign(void)
{
    int dp[MAX_USERS + 1][MAX_BUDGET + 1];
    int i;
    int b;
    int budget = campaign_budget;
    if (budget < MIN_BUDGET)
    {
        budget = MIN_BUDGET;
    }
    if (budget > MAX_BUDGET)
    {
        budget = MAX_BUDGET;
    }
    campaign_budget = budget;
    for (i = 0; i < user_count; i++)
    {
        campaign_value[i] = (int)(direct_influence_score(i) * 100.0 + 0.5);
        campaign_selected[i] = 0;
    }
    /* dp[i][b] = best value using the first i users with budget b */
    for (b = 0; b <= budget; b++)
    {
        dp[0][b] = 0;
    }
    for (i = 1; i <= user_count; i++)
    {
        int cost = users[i - 1].promotion_cost;
        int value = campaign_value[i - 1];
        for (b = 0; b <= budget; b++)
        {
            dp[i][b] = dp[i - 1][b];                  /* skip this user */
            if (cost <= b && dp[i - 1][b - cost] + value > dp[i][b])
            {
                dp[i][b] = dp[i - 1][b - cost] + value;   /* take it */
            }
        }
    }
    /* Walk backwards to find out WHICH users were taken. */
    campaign_total_value = dp[user_count][budget];
    campaign_total_cost = 0;
    b = budget;
    for (i = user_count; i > 0; i--)
    {
        if (dp[i][b] != dp[i - 1][b])
        {
            campaign_selected[i - 1] = 1;
            campaign_total_cost += users[i - 1].promotion_cost;
            b -= users[i - 1].promotion_cost;
        }
    }
}
/* SECTION 8: MAXIMUM FLOW - FORD-FULKERSON (BFS augmenting paths)
       capacity = round(probability * 100)
   Repeatedly find any path with spare capacity (BFS), push as much
   flow as that path allows, and update the residual graph.
   When no path is left, the flow is maximum. The users still
   reachable from the source form one side of the MINIMUM CUT.
   Max Flow = Min Cut  (the program verifies this).
   Complexity: O(E * maxflow) for Ford-Fulkerson.
*/
typedef enum
{
    FLOW_IDLE = 0,
    FLOW_OK,
    FLOW_SAME,
    FLOW_INVALID
} FlowStatus;
static int flow_source = -1;                    /* chosen by the user */
static int flow_target = -1;
static FlowStatus flow_status = FLOW_IDLE;
static int flow_capacity[MAX_USERS][MAX_USERS];
static int flow_residual[MAX_USERS][MAX_USERS];
static int max_flow_value = 0;
static int min_cut_value = 0;
static int flow_augmentations = 0;
static int min_cut_from[MAX_EDGES];
static int min_cut_to[MAX_EDGES];
static int min_cut_count = 0;
/* BFS: is there a path with spare capacity from source to target? */
static int find_augmenting_path(int source, int target, int parent[])
{
    int queue[MAX_USERS];
    int visited[MAX_USERS];
    int front = 0;
    int rear = 0;
    int i;
    for (i = 0; i < user_count; i++)
    {
        visited[i] = 0;
        parent[i] = -1;
    }
    queue[rear++] = source;
    visited[source] = 1;
    while (front < rear)
    {
        int u = queue[front++];
        for (i = 0; i < user_count; i++)
        {
            if (!visited[i] && flow_residual[u][i] > 0)
            {
                visited[i] = 1;
                parent[i] = u;
                if (i == target)
                {
                    return 1;
                }
                queue[rear++] = i;
            }
        }
    }
    return 0;
}
static void calculate_capacity(int source, int target)
{
    int parent[MAX_USERS];
    int reachable[MAX_USERS];
    int queue[MAX_USERS];
    int i;
    int j;
    max_flow_value = 0;
    min_cut_value = 0;
    flow_augmentations = 0;
    min_cut_count = 0;
    flow_status = FLOW_IDLE;
    if (source < 0 || source >= user_count ||
        target < 0 || target >= user_count)
    {
        flow_status = FLOW_INVALID;
        return;
    }
    if (source == target)
    {
        flow_status = FLOW_SAME;
        return;
    }
    /* Probabilities -> integer capacities. */
    for (i = 0; i < user_count; i++)
    {
        for (j = 0; j < user_count; j++)
        {
            flow_capacity[i][j] = 0;
        }
    }
    for (i = 0; i < active_edge_count; i++)
    {
        flow_capacity[active_edges[i].from][active_edges[i].to] +=
            (int)(active_edges[i].probability * 100.0 + 0.5);
    }
    for (i = 0; i < user_count; i++)
    {
        for (j = 0; j < user_count; j++)
        {
            flow_residual[i][j] = flow_capacity[i][j];
        }
    }
    /* Ford-Fulkerson main loop. */
    while (find_augmenting_path(source, target, parent))
    {
        int push = 1000000;
        int v;
        for (v = target; v != source; v = parent[v])
        {
            if (flow_residual[parent[v]][v] < push)
            {
                push = flow_residual[parent[v]][v];     /* bottleneck */
            }
        }
        for (v = target; v != source; v = parent[v])
        {
            flow_residual[parent[v]][v] -= push;
            flow_residual[v][parent[v]] += push;
        }
        max_flow_value += push;
        flow_augmentations++;
    }
    /* Users still reachable from source in the residual graph. */
    {
        int front = 0;
        int rear = 0;
        for (i = 0; i < user_count; i++)
        {
            reachable[i] = 0;
        }
        queue[rear++] = source;
        reachable[source] = 1;
        while (front < rear)
        {
            int u = queue[front++];
            for (i = 0; i < user_count; i++)
            {
                if (!reachable[i] && flow_residual[u][i] > 0)
                {
                    reachable[i] = 1;
                    queue[rear++] = i;
                }
            }
        }
    }
    /* Original edges that leave the reachable side = minimum cut. */
    for (i = 0; i < user_count; i++)
    {
        for (j = 0; j < user_count; j++)
        {
            if (reachable[i] && !reachable[j] && flow_capacity[i][j] > 0 &&
                min_cut_count < MAX_EDGES)
            {
                min_cut_from[min_cut_count] = i;
                min_cut_to[min_cut_count] = j;
                min_cut_value += flow_capacity[i][j];
                min_cut_count++;
            }
        }
    }
    flow_status = FLOW_OK;
}
static int edge_is_min_cut(int from, int to)
{
    int i;
    if (flow_status != FLOW_OK)
    {
        return 0;
    }
    for (i = 0; i < min_cut_count; i++)
    {
        if (min_cut_from[i] == from && min_cut_to[i] == to)
        {
            return 1;
        }
    }
    return 0;
}
/* Net flow that finally travels along from -> to. */
static int edge_flow_amount(int from, int to)
{
    int amount;
    if (flow_status != FLOW_OK)
    {
        return 0;
    }
    amount = flow_capacity[from][to] - flow_residual[from][to];
    return amount > 0 ? amount : 0;
}
/* SECTION 9: KMP - POST / HASHTAG SEARCH
   Step 1: build the LPS table (longest proper prefix that is also a
           suffix) for the pattern.
   Step 2: scan the text ONCE. On a mismatch, the LPS table tells us
           how far the pattern can safely fall back - the text pointer
           never moves backwards.
   After a full match we also fall back with the LPS table, so
   OVERLAPPING matches are found too.   Complexity: O(n + m)
*/
typedef enum
{
    SEARCH_IDLE = 0,
    SEARCH_OK,
    SEARCH_EMPTY_PATTERN,
    SEARCH_EMPTY_TEXT,
    SEARCH_TOO_LONG
} SearchStatus;
static char search_text[MAX_TEXT + 1] = "";         /* editable by user */
static char search_pattern[MAX_PATTERN + 1] = "";   /* editable by user */
static SearchStatus search_status = SEARCH_IDLE;
static int kmp_matches[MAX_TEXT];                   /* start positions */
static int kmp_match_count = 0;
static int kmp_comparisons = 0;
static int lps_table[MAX_PATTERN];
static int lps_length = 0;
static void to_lower_copy(const char *source, char *dest, int max_size)
{
    int i;
    for (i = 0; source[i] != '\0' && i < max_size - 1; i++)
    {
        dest[i] = (char)tolower((unsigned char)source[i]);
    }
    dest[i] = '\0';
}
static void build_lps(const char *pattern, int m, int lps[])
{
    int length = 0;
    int i = 1;
    lps[0] = 0;
    while (i < m)
    {
        if (pattern[i] == pattern[length])
        {
            length++;
            lps[i] = length;
            i++;
        }
        else if (length != 0)
        {
            length = lps[length - 1];
        }
        else
        {
            lps[i] = 0;
            i++;
        }
    }
}
static void search_post(void)
{
    char text[MAX_TEXT + 1];
    char pattern[MAX_PATTERN + 1];
    int n;
    int m;
    int i = 0;
    int j = 0;
    kmp_match_count = 0;
    kmp_comparisons = 0;
    lps_length = 0;
    search_status = SEARCH_IDLE;
    n = (int)strlen(search_text);
    m = (int)strlen(search_pattern);
    if (m == 0)
    {
        search_status = SEARCH_EMPTY_PATTERN;
        return;
    }
    if (n == 0)
    {
        search_status = SEARCH_EMPTY_TEXT;
        return;
    }
    if (m > n)
    {
        search_status = SEARCH_TOO_LONG;
        return;
    }
    /* Search is case-insensitive: #GreenFuture matches #greenfuture. */
    to_lower_copy(search_text, text, MAX_TEXT + 1);
    to_lower_copy(search_pattern, pattern, MAX_PATTERN + 1);
    build_lps(pattern, m, lps_table);
    lps_length = m;
    while (i < n)
    {
        kmp_comparisons++;
        if (text[i] == pattern[j])
        {
            i++;
            j++;
            if (j == m)
            {
                kmp_matches[kmp_match_count++] = i - m;
                j = lps_table[j - 1];            /* allows overlaps */
            }
        }
        else if (j != 0)
        {
            j = lps_table[j - 1];                /* fall back in pattern */
        }
        else
        {
            i++;
        }
    }
    search_status = SEARCH_OK;
}
/* SECTION 10: HUFFMAN CODING - TEXT COMPRESSION
   1. Count how often each character appears.
   2. Repeatedly merge the two LEAST frequent nodes into a parent.
   3. Left edge = bit 0, right edge = bit 1 -> every character gets
      a code. Frequent characters end up with SHORT codes.
   Original size   = characters * 8 bits
   Compressed size = sum( frequency * code length )
   Complexity: O(n + k^2) with this simple array version (k distinct
   characters); a heap would make it O(n + k log k).
*/
typedef enum
{
    COMP_IDLE = 0,
    COMP_OK,
    COMP_EMPTY
} CompressStatus;
typedef struct
{
    int frequency;
    int left;
    int right;
    int symbol;                 /* -1 for internal nodes */
} HuffNode;
static char compression_text[MAX_TEXT + 1] = "";    /* editable by user */
static CompressStatus compression_status = COMP_IDLE;
static int huff_frequency[256];
static char huff_code[256][40];
static int huff_original_bits = 0;
static int huff_compressed_bits = 0;
static int huff_distinct = 0;
static SortItem huff_order[256];           /* symbols, most frequent first */
static char huff_preview[72];              /* first bits of encoded text   */
static int huff_preview_truncated = 0;
/* Remove and return the node with the smallest frequency. */
static int take_lowest(const HuffNode nodes[], int active[], int *count)
{
    int best = 0;
    int node;
    int i;
    for (i = 1; i < *count; i++)
    {
        if (nodes[active[i]].frequency < nodes[active[best]].frequency)
        {
            best = i;
        }
    }
    node = active[best];
    active[best] = active[*count - 1];
    (*count)--;

    return node;
}
/* Walk down the tree, writing 0 for left and 1 for right. */
static void assign_codes(const HuffNode nodes[], int node, char prefix[], int depth)
{
    if (depth > 37)
    {
        return;
    }
    if (nodes[node].symbol >= 0)
    {
        prefix[depth] = '\0';
        strcpy(huff_code[nodes[node].symbol], prefix);
        return;
    }
    prefix[depth] = '0';
    assign_codes(nodes, nodes[node].left, prefix, depth + 1);
    prefix[depth] = '1';
    assign_codes(nodes, nodes[node].right, prefix, depth + 1);
}
static void compress_text(void)
{
    HuffNode nodes[512];
    SortItem temp[256];
    int active[256];
    int active_count = 0;
    int node_count = 0;
    int length;
    int i;
    huff_original_bits = 0;
    huff_compressed_bits = 0;
    huff_distinct = 0;
    huff_preview[0] = '\0';
    huff_preview_truncated = 0;
    compression_status = COMP_IDLE;
    for (i = 0; i < 256; i++)
    {
        huff_frequency[i] = 0;
        huff_code[i][0] = '\0';
    }
    length = (int)strlen(compression_text);
    if (length == 0)
    {
        compression_status = COMP_EMPTY;
        return;
    }
    /* 1. Count character frequencies. */
    for (i = 0; i < length; i++)
    {
        huff_frequency[(unsigned char)compression_text[i]]++;
    }
    /* 2. One leaf per distinct character. */
    for (i = 0; i < 256; i++)
    {
        if (huff_frequency[i] > 0)
        {
            nodes[node_count].frequency = huff_frequency[i];
            nodes[node_count].left = -1;
            nodes[node_count].right = -1;
            nodes[node_count].symbol = i;
            active[active_count++] = node_count;
            node_count++;
        }
    }
    huff_distinct = active_count;
    /* 3. Merge the two smallest nodes until one root remains. */
    if (active_count == 1)
    {
        /* Single symbol: the code needs 1 bit anyway. */
        strcpy(huff_code[nodes[0].symbol], "0");
    }
    else
    {
        char prefix[40];
        while (active_count > 1)
        {
            int first = take_lowest(nodes, active, &active_count);
            int second = take_lowest(nodes, active, &active_count);
            nodes[node_count].frequency =
                nodes[first].frequency + nodes[second].frequency;
            nodes[node_count].left = first;
            nodes[node_count].right = second;
            nodes[node_count].symbol = -1;
            active[active_count++] = node_count;
            node_count++;
        }
        assign_codes(nodes, active[0], prefix, 0);
    }
    /* 4. Size of the compressed text. */
    huff_original_bits = length * 8;
    for (i = 0; i < 256; i++)
    {
        huff_compressed_bits += huff_frequency[i] * (int)strlen(huff_code[i]);
    }
    /* 5. Most frequent characters first (Merge Sort again). */
    {
        int count = 0;
        for (i = 0; i < 256; i++)
        {
            if (huff_frequency[i] > 0)
            {
                huff_order[count].id = i;
                huff_order[count].value = huff_frequency[i];
                count++;
            }
        }
        merge_sort(huff_order, temp, 0, count - 1, 1);
    }
    /* 6. Preview of the real encoded bit string. */
    for (i = 0; i < length; i++)
    {
        const char *code = huff_code[(unsigned char)compression_text[i]];
        if ((int)(strlen(huff_preview) + strlen(code)) >= 44)
        {
            huff_preview_truncated = 1;
            break;
        }
        strcat(huff_preview, code);
    }
    if (i < length)
    {
        huff_preview_truncated = 1;
    }
    compression_status = COMP_OK;
}
/* SECTION 11: APPLICATION STATE */
typedef struct
{
    RECT area;
    int id;
} Button;
#define MAX_BUTTONS 48
static Screen current_screen = SCREEN_OVERVIEW;
static int selected_user = -1;          /* Overview selection */
static int hover_node = -1;
static int hover_button = -1;
static char notice_text[96] = "";       /* short validation message */
static int ui_ready = 0;
static Button buttons[MAX_BUTTONS];     /* rebuilt on every repaint */
static int button_count = 0;
static HFONT font_brand;
static HFONT font_sub;
static HFONT font_heading;
static HFONT font_body;
static HFONT font_body_bold;
static HFONT font_small;
static HFONT font_small_bold;
static HFONT font_metric;
static HFONT font_node;
static HFONT font_mono;
static HWND edit_post;
static HWND edit_pattern;
static HWND edit_compress;
static HBRUSH edit_brush;
static int sample_post_index = 0;
static int sample_text_index = 0;
static const char *nav_labels[SCREEN_COUNT] =
{
    "Overview", "Influence Path", "Influencer Ranking", "Communities",
    "Campaign Planner", "Capacity & Bottleneck", "Post Search", "Compression"
};
static const char *screen_algorithm_names[SCREEN_COUNT] =
{
    "Graph Analysis", "Dijkstra", "Merge Sort", "Kruskal + DSU",
    "0/1 Knapsack", "Ford-Fulkerson", "KMP", "Huffman"
};
/* Samples for the "Next sample" buttons. Users can still type freely. */
static const char *sample_posts[4][2] =
{
    {"Launching our new eco campaign #greenfuture - join the #greenfuture movement and share #GreenFuture with friends!", "#greenfuture"},
    {"Technology trends are changing fast #innovation #tech #innovation", "#innovation"},
    {"banana bandana and ananas: overlapping matches", "ana"},
    {"Community meetup this weekend #community", "#viral"}
};
static const char *sample_texts[4] =
{
    "social network influence pulse",
    "aaaaaaaaaaaaaaaabbbbccd",
    "abracadabra",
    "the quick brown fox jumps over the lazy dog"
};
static const COLORREF community_colors[9] =
{
    RGB(45, 212, 191),  RGB(96, 165, 250),  RGB(167, 139, 250),
    RGB(244, 114, 182), RGB(132, 204, 112), RGB(251, 146, 120),
    RGB(56, 189, 248),  RGB(214, 190, 140), RGB(190, 150, 235)
};
/* Run every algorithm that does not need extra user clicks. */
static void recalculate_everything(void)
{
    activate_current_scenario();
    rank_influencers();
    detect_communities();
    plan_campaign();
    if (path_source >= 0 && path_target >= 0)
    {
        calculate_influence_path(path_source, path_target);
    }
    if (flow_source >= 0 && flow_target >= 0)
    {
        calculate_capacity(flow_source, flow_target);
    }
}
/* SECTION 12: UI HELPERS */
static int clamp_int(int value, int low, int high)
{
    if (value < low)
    {
        return low;
    }
    return value > high ? high : value;
}
/* Mix two colors: pct = 0 gives a, pct = 100 gives b. */
static COLORREF blend(COLORREF a, COLORREF b, int pct)
{
    int r = (GetRValue(a) * (100 - pct) + GetRValue(b) * pct) / 100;
    int g = (GetGValue(a) * (100 - pct) + GetGValue(b) * pct) / 100;
    int bl = (GetBValue(a) * (100 - pct) + GetBValue(b) * pct) / 100;
    return RGB(r, g, bl);
}
static void fill_rect(HDC hdc, int left, int top, int right, int bottom, COLORREF color)
{
    RECT rect;
    HBRUSH brush = CreateSolidBrush(color);
    rect.left = left;
    rect.top = top;
    rect.right = right;
    rect.bottom = bottom;
    FillRect(hdc, &rect, brush);
    DeleteObject(brush);
}
static void fill_round(HDC hdc, int left, int top, int right, int bottom,
                       int radius, COLORREF fill, COLORREF border)
{
    HBRUSH brush = CreateSolidBrush(fill);
    HPEN pen;
    HGDIOBJ old_brush;
    HGDIOBJ old_pen;
    if (border == NO_COLOR)
    {
        pen = (HPEN)GetStockObject(NULL_PEN);
    }
    else
    {
        pen = CreatePen(PS_SOLID, 1, border);
    }
    old_brush = SelectObject(hdc, brush);
    old_pen = SelectObject(hdc, pen);
    RoundRect(hdc, left, top, right, bottom, radius * 2, radius * 2);
    SelectObject(hdc, old_brush);
    SelectObject(hdc, old_pen);
    DeleteObject(brush);
    if (border != NO_COLOR)
    {
        DeleteObject(pen);
    }
}
static void fill_circle(HDC hdc, int x, int y, int radius, COLORREF color)
{
    HBRUSH brush = CreateSolidBrush(color);
    HGDIOBJ old_brush = SelectObject(hdc, brush);
    HGDIOBJ old_pen = SelectObject(hdc, GetStockObject(NULL_PEN));
    Ellipse(hdc, x - radius, y - radius, x + radius + 1, y + radius + 1);
    SelectObject(hdc, old_brush);
    SelectObject(hdc, old_pen);
    DeleteObject(brush);
}
static void draw_circle(HDC hdc, int x, int y, int radius,
                        COLORREF fill, COLORREF border, int border_width)
{
    HBRUSH brush = CreateSolidBrush(fill);
    HPEN pen = CreatePen(PS_SOLID, border_width, border);
    HGDIOBJ old_brush = SelectObject(hdc, brush);
    HGDIOBJ old_pen = SelectObject(hdc, pen);
    Ellipse(hdc, x - radius, y - radius, x + radius + 1, y + radius + 1);
    SelectObject(hdc, old_brush);
    SelectObject(hdc, old_pen);
    DeleteObject(brush);
    DeleteObject(pen);
}
static void draw_ring(HDC hdc, int x, int y, int radius, COLORREF color, int width)
{
    HPEN pen = CreatePen(PS_SOLID, width, color);
    HGDIOBJ old_brush = SelectObject(hdc, GetStockObject(NULL_BRUSH));
    HGDIOBJ old_pen = SelectObject(hdc, pen);
    Ellipse(hdc, x - radius, y - radius, x + radius + 1, y + radius + 1);
    SelectObject(hdc, old_brush);
    SelectObject(hdc, old_pen);
    DeleteObject(pen);
}
static void draw_line(HDC hdc, int x1, int y1, int x2, int y2, COLORREF color, int width)
{
    HPEN pen = CreatePen(PS_SOLID, width, color);
    HGDIOBJ old_pen = SelectObject(hdc, pen);
    MoveToEx(hdc, x1, y1, NULL);
    LineTo(hdc, x2, y2);
    SelectObject(hdc, old_pen);
    DeleteObject(pen);
}
static void draw_gradient_v(HDC hdc, int left, int top, int right, int bottom,
                            COLORREF from, COLORREF to)
{
    int y;
    int height = bottom - top;
    for (y = top; y < bottom; y++)
    {
        fill_rect(hdc, left, y, right, y + 1,
                  blend(from, to, (y - top) * 100 / height));
    }
}
/* Draw text with its top-left corner at (x, y). */
static void draw_text(HDC hdc, const char *text, int x, int y,
                      HFONT font, COLORREF color)
{
    HGDIOBJ old_font = SelectObject(hdc, font);
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, color);
    TextOutA(hdc, x, y, text, (int)strlen(text));
    SelectObject(hdc, old_font);
}
/* Draw text inside a rectangle (alignment / wrapping via flags). */
static void draw_text_in(HDC hdc, const char *text, int left, int top,
                         int right, int bottom, HFONT font, COLORREF color, UINT flags)
{
    RECT rect;
    HGDIOBJ old_font = SelectObject(hdc, font);
    rect.left = left;
    rect.top = top;
    rect.right = right;
    rect.bottom = bottom;
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, color);
    DrawTextA(hdc, text, -1, &rect, flags | DT_NOPREFIX);
    SelectObject(hdc, old_font);
}
static void draw_text_center(HDC hdc, const char *text, int left, int top,
                             int right, int bottom, HFONT font, COLORREF color)
{
    draw_text_in(hdc, text, left, top, right, bottom, font, color,
                 DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}
static void draw_text_right(HDC hdc, const char *text, int right, int y,
                            HFONT font, COLORREF color)
{
    draw_text_in(hdc, text, right - 300, y, right, y + 30, font, color,
                 DT_RIGHT | DT_TOP | DT_SINGLELINE);
}
static int text_width(HDC hdc, HFONT font, const char *text)
{
    SIZE size;
    HGDIOBJ old_font = SelectObject(hdc, font);
    GetTextExtentPoint32A(hdc, text, (int)strlen(text), &size);
    SelectObject(hdc, old_font);
    return size.cx;
}
static void add_button(int id, int left, int top, int right, int bottom)
{
    if (button_count < MAX_BUTTONS)
    {
        buttons[button_count].area.left = left;
        buttons[button_count].area.top = top;
        buttons[button_count].area.right = right;
        buttons[button_count].area.bottom = bottom;
        buttons[button_count].id = id;
        button_count++;
    }
}
/* A rounded button that registers itself for mouse clicks. */
static void draw_button(HDC hdc, int id, const char *label, int left, int top,
                        int right, int bottom, HFONT font, int primary)
{
    int hot = (hover_button == id);
    COLORREF fill;
    COLORREF border;
    COLORREF text;
    add_button(id, left, top, right, bottom);
    if (primary)
    {
        fill = hot ? blend(COL_TEAL, RGB(255, 255, 255), 22) : COL_TEAL;
        border = fill;
        text = COL_DARK_TEXT;
    }
    else
    {
        fill = hot ? COL_CARD_HI : COL_CARD;
        border = hot ? COL_TEAL : COL_LINE;
        text = hot ? COL_TEXT : COL_MUTED;
    }
    fill_round(hdc, left, top, right, bottom, 8, fill, border);
    draw_text_center(hdc, label, left, top, right, bottom, font, text);
}
/* Small rounded label, e.g. "SOURCE" above a node. */
static void draw_tag(HDC hdc, int center_x, int center_y, const char *text, COLORREF color)
{
    int width = text_width(hdc, font_small_bold, text) + 14;
    fill_round(hdc, center_x - width / 2, center_y - 9,
               center_x + width / 2, center_y + 9, 9, color, NO_COLOR);
    draw_text_center(hdc, text, center_x - width / 2, center_y - 9,
                     center_x + width / 2, center_y + 9,
                     font_small_bold, COL_DARK_TEXT);
}
/* Little label on an edge, e.g. "0.82". */
static void draw_edge_label(HDC hdc, int x, int y, const char *text, COLORREF color)
{
    int width = text_width(hdc, font_small_bold, text) + 12;
    fill_round(hdc, x - width / 2, y - 9, x + width / 2, y + 9, 6,
               COL_BG, color);
    draw_text_center(hdc, text, x - width / 2, y - 9, x + width / 2, y + 9,
                     font_small_bold, color);
}
static void draw_check(HDC hdc, int x, int y, COLORREF color)
{
    draw_line(hdc, x, y + 5, x + 4, y + 9, color, 2);
    draw_line(hdc, x + 4, y + 9, x + 12, y, color, 2);
}
/* Draw a title + hint at the top-left of the center canvas. */
static void draw_canvas_title(HDC hdc, const char *title, const char *hint)
{
    draw_text(hdc, title, CANVAS_L + 24, CANVAS_T + 14, font_heading, COL_TEXT);
    draw_text(hdc, hint, CANVAS_L + 24, CANVAS_T + 44, font_small, COL_MUTED);
}
/* One legend entry; returns the x where the next one should start. */
static int draw_legend_item(HDC hdc, int x, int y, COLORREF color,
                            int as_line, const char *text)
{
    if (as_line)
    {
        draw_line(hdc, x, y + 7, x + 22, y + 7, color, 3);
        draw_text(hdc, text, x + 30, y, font_small, COL_MUTED);
        return x + 30 + text_width(hdc, font_small, text) + 26;
    }
    fill_circle(hdc, x + 5, y + 7, 5, color);
    draw_text(hdc, text, x + 17, y, font_small, COL_MUTED);
    return x + 17 + text_width(hdc, font_small, text) + 24;
}
/* Probability bar row: "label ....... bar  value" */
static void draw_prob_row(HDC hdc, int y, const char *label, double fraction,
                          const char *value, COLORREF color)
{
    int bar_left = PX0 + 118;
    int bar_right = PX1 - 54;
    int filled = (int)((bar_right - bar_left) * clamp_int((int)(fraction * 1000), 0, 1000) / 1000);
    draw_text(hdc, label, PX0, y, font_small, COL_TEXT);
    fill_round(hdc, bar_left, y + 6, bar_right, y + 12, 3, COL_LINE, NO_COLOR);
    if (filled > 6)
    {
        fill_round(hdc, bar_left, y + 6, bar_left + filled, y + 12, 3, color, NO_COLOR);
    }
    draw_text_right(hdc, value, PX1, y, font_small_bold, color);
}
/* Card with a small label and a big value. */
static void draw_tile(HDC hdc, int left, int top, int right, int bottom,
                      const char *label, const char *value,
                      COLORREF value_color, HFONT value_font)
{
    fill_round(hdc, left, top, right, bottom, 10, COL_CARD, COL_LINE);
    draw_text(hdc, label, left + 12, top + 9, font_small, COL_MUTED);
    draw_text(hdc, value, left + 12, top + 27, value_font, value_color);
}
/* value + stepper used for k and the budget. */
static void draw_stepper(HDC hdc, int minus_id, int plus_id, int top,
                         const char *caption, const char *value)
{
    fill_round(hdc, PX0, top, PX1, top + 68, 12, COL_CARD, COL_LINE);
    draw_button(hdc, minus_id, "-", PX0 + 10, top + 10, PX0 + 58, top + 58,
                font_heading, 0);
    draw_button(hdc, plus_id, "+", PX1 - 58, top + 10, PX1 - 10, top + 58,
                font_heading, 0);
    draw_text_center(hdc, caption, PX0 + 62, top + 8, PX1 - 62, top + 28,
                     font_small, COL_MUTED);
    draw_text_center(hdc, value, PX0 + 62, top + 26, PX1 - 62, top + 62,
                     font_heading, COL_TEAL);
}
/* Window frame: header, sidebar, status strip */
static void draw_logo(HDC hdc, int x, int y)
{
    POINT points[6];
    HPEN pen = CreatePen(PS_SOLID, 3, COL_DARK_TEXT);
    HGDIOBJ old_pen;
    fill_circle(hdc, x, y, 27, blend(COL_HEADER_BOT, COL_TEAL, 20));
    fill_circle(hdc, x, y, 21, COL_TEAL);
    points[0].x = x - 14; points[0].y = y;
    points[1].x = x - 7;  points[1].y = y;
    points[2].x = x - 3;  points[2].y = y - 11;
    points[3].x = x + 3;  points[3].y = y + 11;
    points[4].x = x + 7;  points[4].y = y;
    points[5].x = x + 14; points[5].y = y;
    old_pen = SelectObject(hdc, pen);
    Polyline(hdc, points, 6);
    SelectObject(hdc, old_pen);
    DeleteObject(pen);
}
static void draw_header(HDC hdc)
{
    int width;
    int x;
    draw_gradient_v(hdc, 0, 0, WIN_W, HEADER_H, COL_HEADER_TOP, COL_HEADER_BOT);
    fill_rect(hdc, 0, HEADER_H - 1, WIN_W, HEADER_H, COL_LINE);
    draw_logo(hdc, 46, 42);
    draw_text(hdc, "INFLUENCE PULSE", 86, 14, font_brand, COL_TEXT);
    draw_text(hdc, "Social Network Decision Lab", 88, 50, font_sub, COL_MUTED);
    /* Active module chip. */
    x = 440;
    draw_text(hdc, "ACTIVE MODULE", x, 20, font_small, COL_MUTED);
    draw_text(hdc, nav_labels[current_screen], x, 40, font_body_bold, COL_TEXT);
    width = text_width(hdc, font_body_bold, nav_labels[current_screen]);
    {
        const char *algorithm = screen_algorithm_names[current_screen];
        int chip_width = text_width(hdc, font_small_bold, algorithm) + 20;

        fill_round(hdc, x + width + 14, 41, x + width + 14 + chip_width, 61, 10,
                   blend(COL_HEADER_BOT, COL_TEAL, 16), COL_TEAL);
        draw_text_center(hdc, algorithm, x + width + 14, 41,
                         x + width + 14 + chip_width, 61,
                         font_small_bold, COL_TEAL);
    }
    /* Scenario switch: NORMAL NETWORK | VIRAL SHOCK */
    draw_text(hdc, "SCENARIO", 966, 10, font_small, COL_MUTED);
    fill_round(hdc, 966, 28, 1256, 66, 19, COL_BG, COL_LINE);
    add_button(BTN_SCENARIO_NORMAL, 966, 28, 1110, 66);
    add_button(BTN_SCENARIO_SHOCK, 1110, 28, 1256, 66);
    if (!shock_mode)
    {
        fill_round(hdc, 969, 31, 1110, 63, 16, COL_TEAL, NO_COLOR);
    }
    else
    {
        fill_round(hdc, 1112, 31, 1253, 63, 16, COL_SHOCK, NO_COLOR);
    }
    draw_text_center(hdc, "NORMAL NETWORK", 966, 28, 1110, 66, font_small_bold,
                     !shock_mode ? COL_DARK_TEXT :
                     (hover_button == BTN_SCENARIO_NORMAL ? COL_TEXT : COL_MUTED));
    draw_text_center(hdc, "VIRAL SHOCK", 1110, 28, 1256, 66, font_small_bold,
                     shock_mode ? COL_DARK_TEXT :
                     (hover_button == BTN_SCENARIO_SHOCK ? COL_TEXT : COL_MUTED));
}
/* Label + value + thin bar for the sidebar "Network Pulse" card. */
static void draw_meter(HDC hdc, int y, const char *label, const char *value,
                       double fraction, COLORREF color)
{
    int left = 26;
    int right = SIDEBAR_W - 26;
    int filled = (int)((right - left) * clamp_int((int)(fraction * 1000), 0, 1000) / 1000);
    draw_text(hdc, label, left, y, font_small, COL_MUTED);
    draw_text_right(hdc, value, right, y, font_small_bold, COL_TEXT);
    fill_round(hdc, left, y + 20, right, y + 25, 2, COL_LINE, NO_COLOR);
    if (filled > 4)
    {
        fill_round(hdc, left, y + 20, left + filled, y + 25, 2, color, NO_COLOR);
    }
}
static void draw_sidebar(HDC hdc)
{
    char buffer[64];
    COLORREF accent = shock_mode ? COL_SHOCK : COL_TEAL;
    int i;
    fill_rect(hdc, 0, HEADER_H, SIDEBAR_W, STATUS_Y, COL_SIDEBAR);
    fill_rect(hdc, SIDEBAR_W - 1, HEADER_H, SIDEBAR_W, STATUS_Y, COL_LINE);
    draw_text(hdc, "ANALYSIS MODULES", 26, 102, font_small_bold, COL_MUTED);
    for (i = 0; i < SCREEN_COUNT; i++)
    {
        int top = 126 + i * 52;
        int active = (current_screen == (Screen)i);
        int hot = (hover_button == BTN_NAV_FIRST + i);
        add_button(BTN_NAV_FIRST + i, 12, top, SIDEBAR_W - 12, top + 44);
        if (active)
        {
            fill_round(hdc, 12, top, SIDEBAR_W - 12, top + 44, 10,
                       blend(COL_SIDEBAR, COL_TEAL, 14), NO_COLOR);
            fill_rect(hdc, 12, top + 10, 15, top + 34, COL_TEAL);
        }
        else if (hot)
        {
            fill_round(hdc, 12, top, SIDEBAR_W - 12, top + 44, 10, COL_CARD, NO_COLOR);
        }
        sprintf(buffer, "%02d", i + 1);
        fill_round(hdc, 24, top + 9, 52, top + 35, 8,
                   active ? COL_TEAL : COL_CARD, NO_COLOR);
        draw_text_center(hdc, buffer, 24, top + 9, 52, top + 35, font_small_bold,
                         active ? COL_DARK_TEXT : COL_MUTED);
        draw_text_in(hdc, nav_labels[i], 64, top, SIDEBAR_W - 14, top + 44,
                     font_body, active || hot ? COL_TEXT : COL_MUTED,
                     DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    }
    /* Live network pulse card. */
    fill_round(hdc, 12, 560, SIDEBAR_W - 12, 752, 12, COL_CARD, COL_LINE);
    draw_text(hdc, "NETWORK PULSE", 26, 572, font_small_bold, COL_MUTED);
    draw_text(hdc, shock_mode ? "Viral Shock" : "Normal Network", 26, 590,
              font_body_bold, accent);
    sprintf(buffer, "%.2f", average_strength());
    draw_meter(hdc, 624, "Average tie strength", buffer, average_strength(), accent);
    sprintf(buffer, "%.2f", network_density());
    draw_meter(hdc, 662, "Network density", buffer, network_density() * 2.0, COL_BLUE);
    sprintf(buffer, "%d of %d", strong_edge_count(), active_edge_count);
    draw_meter(hdc, 700, "Strong ties (0.80+)", buffer,
               (double)strong_edge_count() / (double)active_edge_count, COL_AMBER);
}
static void draw_status_strip(HDC hdc)
{
    char buffer[64];
    char upper[32];
    int x = 28;
    int i;
    const char *name = screen_algorithm_names[current_screen];
    fill_rect(hdc, 0, STATUS_Y, WIN_W, WIN_H, COL_HEADER_BOT);
    fill_rect(hdc, 0, STATUS_Y, WIN_W, STATUS_Y + 1, COL_LINE);
    for (i = 0; name[i] != '\0' && i < 31; i++)
    {
        upper[i] = (char)toupper((unsigned char)name[i]);
    }
    upper[i] = '\0';
    fill_circle(hdc, x, STATUS_Y + 18, 4, shock_mode ? COL_SHOCK : COL_TEAL);
    x += 14;
    sprintf(buffer, "%d USERS", user_count);
    draw_text(hdc, buffer, x, STATUS_Y + 10, font_small_bold, COL_TEXT);
    x += text_width(hdc, font_small_bold, buffer) + 36;
    sprintf(buffer, "%d RELATIONSHIPS", active_edge_count);
    draw_text(hdc, buffer, x, STATUS_Y + 10, font_small_bold, COL_TEXT);
    x += text_width(hdc, font_small_bold, buffer) + 36;
    strcpy(buffer, shock_mode ? "VIRAL SHOCK" : "NORMAL NETWORK");
    draw_text(hdc, buffer, x, STATUS_Y + 10, font_small_bold,
              shock_mode ? COL_SHOCK : COL_TEAL);
    x += text_width(hdc, font_small_bold, buffer) + 36;
    draw_text(hdc, upper, x, STATUS_Y + 10, font_small_bold, COL_AMBER);
    draw_text_right(hdc, "DAA Project  |  Influence Pulse  |  C17 + Win32 GDI",
                    WIN_W - 28, STATUS_Y + 10, font_small, COL_MUTED);
}
/* SECTION 13: NETWORK DRAWING */
typedef struct
{
    COLORREF fill;
    COLORREF border;
    COLORREF text;
    COLORREF label;
    int radius;
    int border_width;
    int glow;                   /* 1 = soft halo */
    COLORREF glow_color;
    int badge;                  /* rank badge 1..3, 0 = none */
    int ring;                   /* thin selection ring */
    const char *tag;            /* SOURCE / TARGET */
    COLORREF tag_color;
} NodeStyle;
typedef struct
{
    COLORREF color;
    int width;
    int emphasized;             /* drawn on top, with a label */
    int label_kind;             /* 0 none, 1 probability, 2 capacity, 3 flow/capacity */
} EdgeStyle;
static NodeStyle node_styles[MAX_USERS];    /* recomputed every repaint */
static void make_node_dim(NodeStyle *s)
{
    s->fill = COL_DIM_NODE;
    s->border = COL_DIM_BORDER;
    s->text = COL_DIM_TEXT;
    s->label = COL_DIM_TEXT;
    s->radius = 18;
    s->border_width = 1;
}
static void make_node_focus(NodeStyle *s, COLORREF accent, int radius)
{
    s->fill = blend(COL_NODE, accent, 28);
    s->border = accent;
    s->text = COL_TEXT;
    s->label = COL_TEXT;
    s->radius = radius;
    s->border_width = 3;
    s->glow = 1;
    s->glow_color = accent;
}
/* Decide how user i looks on the current screen. */
static void compute_node_style(int i, NodeStyle *s)
{
    s->fill = COL_NODE;
    s->border = COL_NODE_BORDER;
    s->text = COL_TEXT;
    s->label = COL_MUTED;
    s->radius = 22;
    s->border_width = 2;
    s->glow = 0;
    s->glow_color = COL_TEAL;
    s->badge = 0;
    s->ring = 0;
    s->tag = NULL;
    s->tag_color = COL_TEAL;
    if (current_screen == SCREEN_OVERVIEW && selected_user >= 0)
    {
        if (i == selected_user)
        {
            make_node_focus(s, COL_TEAL, 28);
        }
        else if (users_are_connected(selected_user, i))
        {
            s->border = blend(COL_NODE_BORDER, COL_TEAL, 55);
            s->label = COL_TEXT;
        }
        else
        {
            make_node_dim(s);
        }
    }
    if (current_screen == SCREEN_PATH || current_screen == SCREEN_CAPACITY)
    {
        int source = (current_screen == SCREEN_PATH) ? path_source : flow_source;
        int target = (current_screen == SCREEN_PATH) ? path_target : flow_target;
        if (current_screen == SCREEN_PATH && path_status == PATH_OK)
        {
            if (node_on_path(i))
            {
                s->fill = blend(COL_NODE, COL_TEAL, 22);
                s->border = COL_TEAL;
                s->label = COL_TEXT;
                s->radius = 25;
                s->border_width = 3;
            }
            else
            {
                make_node_dim(s);
            }
        }
        if (i == source)
        {
            make_node_focus(s, COL_TEAL, 29);
            s->tag = "SOURCE";
            s->tag_color = COL_TEAL;
        }
        if (i == target)
        {
            make_node_focus(s, COL_AMBER, 29);
            s->tag = "TARGET";
            s->tag_color = COL_AMBER;
        }
    }
    if (current_screen == SCREEN_RANKING)
    {
        int rank = get_user_rank(i);
        double top_score = ranking[0].value;
        double fraction = top_score > 0.0 ? direct_influence_score(i) / top_score : 0.0;
        s->radius = 17 + (int)(fraction * 13.0);
        if (rank >= 1 && rank <= 3)
        {
            COLORREF medal = rank == 1 ? COL_AMBER :
                             (rank == 2 ? RGB(200, 212, 226) : RGB(205, 127, 80));
            s->badge = rank;
            s->border = medal;
            s->border_width = 3;
            s->fill = blend(COL_NODE, medal, 16);
            s->label = COL_TEXT;
            if (rank == 1)
            {
                s->glow = 1;
                s->glow_color = medal;
            }
        }
    }
    if (current_screen == SCREEN_COMMUNITIES)
    {
        COLORREF color = community_colors[community_of[i] % 9];
        s->border = color;
        s->fill = blend(COL_NODE, color, 20);
        s->radius = 24;
        s->border_width = 3;
        s->label = COL_TEXT;
    }
    if (current_screen == SCREEN_CAMPAIGN)
    {
        if (campaign_selected[i])
        {
            make_node_focus(s, COL_AMBER, 27);
        }
        else
        {
            make_node_dim(s);
        }
    }
    if ((current_screen == SCREEN_RANKING || current_screen == SCREEN_COMMUNITIES ||
         current_screen == SCREEN_CAMPAIGN) && i == selected_user)
    {
        s->ring = 1;
    }
    if (i == hover_node)
    {
        s->radius += 2;
        s->border = blend(s->border, RGB(255, 255, 255), 35);
    }
}
/* Decide how relationship number e looks on the current screen. */
static void compute_edge_style(int e, EdgeStyle *s)
{
    int from = active_edges[e].from;
    int to = active_edges[e].to;
    double p = active_edges[e].probability;
    s->color = blend(COL_EDGE_WEAK, COL_EDGE_STRONG, (int)(p * 100.0));
    s->width = p >= 0.80 ? 3 : (p >= 0.50 ? 2 : 1);
    s->emphasized = 0;
    s->label_kind = 0;
    if (edge_changed_in_shock(e))
    {
        s->color = blend(s->color, COL_SHOCK, 75);
    }
    if (current_screen == SCREEN_OVERVIEW && selected_user >= 0)
    {
        if (from == selected_user || to == selected_user)
        {
            s->color = COL_TEAL;
            s->width = 3;
            s->emphasized = 1;
            s->label_kind = 1;
        }
        else
        {
            s->color = COL_EDGE_DIM;
            s->width = 1;
        }
    }
    if (current_screen == SCREEN_PATH && path_status == PATH_OK)
    {
        if (edge_on_path(from, to))
        {
            s->color = COL_TEAL;
            s->width = 5;
            s->emphasized = 1;
            s->label_kind = 1;
        }
        else
        {
            s->color = COL_EDGE_DIM;
            s->width = 1;
        }
    }
    if (current_screen == SCREEN_COMMUNITIES)
    {
        if (community_of[from] == community_of[to])
        {
            s->color = blend(COL_EDGE_DIM, community_colors[community_of[from] % 9], 70);
            s->width = 2;
            s->emphasized = 1;
        }
        else
        {
            s->color = COL_EDGE_DIM;
            s->width = 1;
        }
    }
    if (current_screen == SCREEN_CAMPAIGN)
    {
        if (campaign_selected[from] && campaign_selected[to])
        {
            s->color = blend(COL_EDGE_DIM, COL_AMBER, 65);
            s->width = 2;
            s->emphasized = 1;
        }
        else
        {
            s->color = COL_EDGE_DIM;
            s->width = 1;
        }
    }
    if (current_screen == SCREEN_CAPACITY && flow_status == FLOW_OK)
    {
        if (edge_is_min_cut(from, to))
        {
            s->color = COL_AMBER;
            s->width = 5;
            s->emphasized = 1;
            s->label_kind = 2;
        }
        else if (edge_flow_amount(from, to) > 0)
        {
            s->color = COL_TEAL;
            s->width = 3;
            s->emphasized = 1;
            s->label_kind = 3;
        }
        else
        {
            s->color = COL_EDGE_DIM;
            s->width = 1;
        }
    }
}
static void draw_arrow_head(HDC hdc, double tip_x, double tip_y,
                            double ux, double uy, COLORREF color, int size)
{
    POINT points[3];
    HBRUSH brush = CreateSolidBrush(color);
    HPEN pen = CreatePen(PS_SOLID, 1, color);
    HGDIOBJ old_brush = SelectObject(hdc, brush);
    HGDIOBJ old_pen = SelectObject(hdc, pen);
    double px = -uy;
    double py = ux;
    points[0].x = (LONG)tip_x;
    points[0].y = (LONG)tip_y;
    points[1].x = (LONG)(tip_x - ux * size + px * size * 0.55);
    points[1].y = (LONG)(tip_y - uy * size + py * size * 0.55);
    points[2].x = (LONG)(tip_x - ux * size - px * size * 0.55);
    points[2].y = (LONG)(tip_y - uy * size - py * size * 0.55);
    Polygon(hdc, points, 3);
    SelectObject(hdc, old_brush);
    SelectObject(hdc, old_pen);
    DeleteObject(brush);
    DeleteObject(pen);
}
static void draw_edge(HDC hdc, int e, const EdgeStyle *style)
{
    int from = active_edges[e].from;
    int to = active_edges[e].to;
    double dx = (double)(users[to].x - users[from].x);
    double dy = (double)(users[to].y - users[from].y);
    double length = sqrt(dx * dx + dy * dy);
    double ux;
    double uy;
    double px;
    double py;
    double x1;
    double y1;
    double x2;
    double y2;
    if (length < 1.0)
    {
        return;
    }
    ux = dx / length;
    uy = dy / length;
    px = -uy;                    /* sideways shift keeps A->B and B->A apart */
    py = ux;
    x1 = users[from].x + ux * (node_styles[from].radius + 4) + px * 5.0;
    y1 = users[from].y + uy * (node_styles[from].radius + 4) + py * 5.0;
    x2 = users[to].x - ux * (node_styles[to].radius + 4) + px * 5.0;
    y2 = users[to].y - uy * (node_styles[to].radius + 4) + py * 5.0;
    draw_line(hdc, (int)x1, (int)y1, (int)x2, (int)y2, style->color, style->width);
    draw_arrow_head(hdc, x2, y2, ux, uy, style->color, style->emphasized ? 12 : 9);
    if (style->label_kind != 0)
    {
        char text[32];
        int mx = (int)((x1 + x2) / 2.0 + px * 13.0);
        int my = (int)((y1 + y2) / 2.0 + py * 13.0);
        if (style->label_kind == 1)
        {
            sprintf(text, "%.2f", active_edges[e].probability);
        }
        else if (style->label_kind == 2)
        {
            sprintf(text, "cap %d", flow_capacity[from][to]);
        }
        else
        {
            sprintf(text, "%d/%d", edge_flow_amount(from, to), flow_capacity[from][to]);
        }
        draw_edge_label(hdc, mx, my, text, style->color);
    }
}
static void draw_node(HDC hdc, int i, const NodeStyle *s)
{
    int x = users[i].x;
    int y = users[i].y;
    char initial[2];
    int k;
    if (s->glow)
    {
        for (k = 3; k >= 1; k--)
        {
            fill_circle(hdc, x, y, s->radius + k * 6,
                        blend(COL_CANVAS, s->glow_color, 28 - k * 7));
        }
    }
    fill_circle(hdc, x + 2, y + 3, s->radius, COL_SHADOW);
    draw_circle(hdc, x, y, s->radius, s->fill, s->border, s->border_width);
    if (s->ring)
    {
        draw_ring(hdc, x, y, s->radius + 7, COL_TEAL, 1);
    }
    initial[0] = users[i].name[0];
    initial[1] = '\0';
    draw_text_center(hdc, initial, x - s->radius, y - s->radius,
                     x + s->radius, y + s->radius, font_node, s->text);

    draw_text_center(hdc, users[i].name, x - 60, y + s->radius + 4,
                     x + 60, y + s->radius + 22, font_small_bold, s->label);
    if (s->tag != NULL)
    {
        draw_tag(hdc, x, y - s->radius - 16, s->tag, s->tag_color);
    }
    if (s->badge > 0)
    {
        char number[4];
        COLORREF medal = s->badge == 1 ? COL_AMBER :
                         (s->badge == 2 ? RGB(200, 212, 226) : RGB(205, 127, 80));
        sprintf(number, "%d", s->badge);
        fill_circle(hdc, x + s->radius - 2, y - s->radius + 2, 11, medal);
        draw_text_center(hdc, number, x + s->radius - 13, y - s->radius - 9,
                         x + s->radius + 9, y - s->radius + 13,
                         font_small_bold, COL_DARK_TEXT);
    }
}
/* Soft dots + radar rings behind the network. */
static void draw_canvas_background(HDC hdc)
{
    int x;
    int y;
    int center_x = (CANVAS_L + CANVAS_R) / 2;
    int center_y = 430;
    fill_round(hdc, CANVAS_L, CANVAS_T, CANVAS_R, CANVAS_B, 14, COL_CANVAS, COL_LINE);
    SaveDC(hdc);
    IntersectClipRect(hdc, CANVAS_L + 1, CANVAS_T + 1, CANVAS_R - 1, CANVAS_B - 1);
    for (x = CANVAS_L + 20; x < CANVAS_R; x += 32)
    {
        for (y = CANVAS_T + 20; y < CANVAS_B; y += 32)
        {
            fill_rect(hdc, x, y, x + 2, y + 2, COL_RING);
        }
    }
    if (current_screen != SCREEN_SEARCH && current_screen != SCREEN_COMPRESSION)
    {
        draw_ring(hdc, center_x, center_y, 150, COL_RING, 1);
        draw_ring(hdc, center_x, center_y, 260, COL_RING, 1);
        draw_ring(hdc, center_x, center_y, 370, COL_RING, 1);
    }
    RestoreDC(hdc, -1);
}
static void draw_network_legend(HDC hdc)
{
    int x = CANVAS_L + 24;
    int y = CANVAS_B - 28;
    int i;
    char text[16];
    fill_rect(hdc, CANVAS_L + 20, y - 10, CANVAS_R - 20, y - 9, COL_LINE);
    if (current_screen == SCREEN_OVERVIEW)
    {
        x = draw_legend_item(hdc, x, y, COL_EDGE_STRONG, 1, "Strong tie (0.80+)");
        x = draw_legend_item(hdc, x, y, COL_EDGE_WEAK, 1, "Normal tie");
        if (shock_mode)
        {
            x = draw_legend_item(hdc, x, y, COL_SHOCK, 1, "New / stronger in shock");
        }
        draw_legend_item(hdc, x, y, COL_TEAL, 1, "Arrow = direction of influence");
    }
    else if (current_screen == SCREEN_PATH)
    {
        x = draw_legend_item(hdc, x, y, COL_TEAL, 1, "Most likely route");
        x = draw_legend_item(hdc, x, y, COL_TEAL, 0, "Source");
        draw_legend_item(hdc, x, y, COL_AMBER, 0, "Target");
    }
    else if (current_screen == SCREEN_RANKING)
    {
        x = draw_legend_item(hdc, x, y, COL_AMBER, 0, "Rank 1");
        x = draw_legend_item(hdc, x, y, RGB(200, 212, 226), 0, "Rank 2");
        x = draw_legend_item(hdc, x, y, RGB(205, 127, 80), 0, "Rank 3");
        draw_legend_item(hdc, x, y, COL_MUTED, 0, "Bigger node = higher influence score");
    }
    else if (current_screen == SCREEN_COMMUNITIES)
    {
        for (i = 0; i < community_count; i++)
        {
            sprintf(text, "Group %d", i + 1);
            x = draw_legend_item(hdc, x, y, community_colors[i % 9], 0, text);
        }
    }
    else if (current_screen == SCREEN_CAMPAIGN)
    {
        x = draw_legend_item(hdc, x, y, COL_AMBER, 0, "Selected by Knapsack");
        draw_legend_item(hdc, x, y, COL_DIM_BORDER, 0, "Not selected");
    }
    else if (current_screen == SCREEN_CAPACITY)
    {
        x = draw_legend_item(hdc, x, y, COL_TEAL, 1, "Carries flow (flow/capacity)");
        draw_legend_item(hdc, x, y, COL_AMBER, 1, "Minimum cut = bottleneck");
    }
}
/* Draws edges first (weak, then emphasized), then the users. */
static void draw_network(HDC hdc)
{
    EdgeStyle edge_styles[MAX_EDGES];
    int pass;
    int i;
    for (i = 0; i < user_count; i++)
    {
        compute_node_style(i, &node_styles[i]);
    }
    for (i = 0; i < active_edge_count; i++)
    {
        compute_edge_style(i, &edge_styles[i]);
    }
    for (pass = 0; pass < 2; pass++)
    {
        for (i = 0; i < active_edge_count; i++)
        {
            if (edge_styles[i].emphasized == pass)
            {
                draw_edge(hdc, i, &edge_styles[i]);
            }
        }
    }
    for (i = 0; i < user_count; i++)
    {
        draw_node(hdc, i, &node_styles[i]);
    }
    draw_network_legend(hdc);
}
/* SECTION 14: RESULT PANELS AND SCREEN VIEWS */
/* shared pieces of the right panel */
static void panel_header(HDC hdc, const char *title, const char *subtitle)
{
    fill_round(hdc, PANEL_L, PANEL_T, PANEL_R, PANEL_B, 14, COL_PANEL, COL_LINE);
    draw_text(hdc, "INSIGHT", PX0, 112, font_small_bold, COL_TEAL);
    draw_text(hdc, title, PX0, 130, font_heading, COL_TEXT);
    draw_text(hdc, subtitle, PX0, 158, font_small, COL_MUTED);
    fill_rect(hdc, PX0, 178, PX1, 179, COL_LINE);
}
static void panel_footer(HDC hdc, const char *line1, const char *line2)
{
    fill_round(hdc, PX0, 676, PX1, 738, 10, COL_CARD, COL_LINE);
    fill_rect(hdc, PX0, 690, PX0 + 3, 724, COL_TEAL);

    draw_text(hdc, line1, PX0 + 16, 686, font_body_bold, COL_TEAL);
    draw_text(hdc, line2, PX0 + 16, 708, font_small, COL_MUTED);
}
/* Amber validation message just above the footer. */
static void panel_notice_at(HDC hdc, int top)
{
    if (notice_text[0] == '\0')
    {
        return;
    }
    fill_round(hdc, PX0, top, PX1, top + 32, 10,
               blend(COL_PANEL, COL_AMBER, 14), COL_AMBER);
    draw_text_in(hdc, notice_text, PX0 + 12, top, PX1 - 12, top + 32, font_small,
                 COL_AMBER, DT_LEFT | DT_VCENTER | DT_WORDBREAK);
}
static void panel_notice(HDC hdc)
{
    panel_notice_at(hdc, 634);
}
static void draw_instruction(HDC hdc, int top, const char *step,
                             const char *title, const char *text)
{
    fill_round(hdc, PX0, top, PX1, top + 96, 12, COL_CARD, COL_LINE);
    draw_text(hdc, step, PX0 + 16, top + 12, font_small_bold, COL_TEAL);
    draw_text(hdc, title, PX0 + 16, top + 30, font_heading, COL_TEXT);
    draw_text(hdc, text, PX0 + 16, top + 64, font_body, COL_MUTED);
}
static void draw_endpoint_chip(HDC hdc, int left, int right, int top,
                               const char *label, int user, COLORREF color)
{
    fill_round(hdc, left, top, right, top + 58, 10, COL_CARD,
               user >= 0 ? color : COL_LINE);
    draw_text(hdc, label, left + 12, top + 8, font_small_bold,
              user >= 0 ? color : COL_MUTED);
    draw_text(hdc, user >= 0 ? users[user].name : "-", left + 12, top + 25,
              font_heading, user >= 0 ? COL_TEXT : COL_MUTED);
}
static void draw_endpoint_pair(HDC hdc, int source, int target, int top)
{
    int half = (PX1 - PX0 - 12) / 2;
    draw_endpoint_chip(hdc, PX0, PX0 + half, top, "SOURCE", source, COL_TEAL);
    draw_endpoint_chip(hdc, PX1 - half, PX1, top, "TARGET", target, COL_AMBER);
}
/* 1. Overview */
static void draw_panel_overview(HDC hdc)
{
    char buffer[96];
    char value[32];
    int y;
    int i;
    int shown;
    panel_header(hdc, "Overview", "Click a user to inspect them");
    if (selected_user < 0)
    {
        int strongest = strongest_edge_index();
        draw_instruction(hdc, 194, "STEP 1", "Select a user", "Click any node in the network.");
        sprintf(buffer, "%d", user_count);
        draw_tile(hdc, PX0, 306, PX0 + 130, 366, "USERS", buffer, COL_TEXT, font_heading);
        sprintf(buffer, "%d", active_edge_count);
        draw_tile(hdc, PX1 - 130, 306, PX1, 366, "RELATIONSHIPS", buffer, COL_TEAL, font_heading);
        sprintf(buffer, "%.2f", average_strength());
        draw_tile(hdc, PX0, 376, PX0 + 130, 436, "AVG STRENGTH", buffer, COL_TEXT, font_heading);
        sprintf(buffer, "%.2f", network_density());
        draw_tile(hdc, PX1 - 130, 376, PX1, 436, "DENSITY", buffer, COL_TEXT, font_heading);
        draw_text(hdc, "STRONGEST RELATIONSHIP", PX0, 458, font_small_bold, COL_MUTED);
        sprintf(buffer, "%s -> %s", users[active_edges[strongest].from].name,
                users[active_edges[strongest].to].name);
        sprintf(value, "%.2f", active_edges[strongest].probability);
        draw_prob_row(hdc, 482, buffer, active_edges[strongest].probability, value, COL_TEAL);
        draw_text(hdc, "MOST INFLUENTIAL USER", PX0, 520, font_small_bold, COL_MUTED);
        sprintf(buffer, "%s", users[ranking[0].id].name);
        sprintf(value, "%.2f", ranking[0].value);
        draw_prob_row(hdc, 544, buffer, ranking[0].value / 3.5, value, COL_AMBER);
        draw_text_in(hdc,
                     shock_mode ? "Viral Shock: coral ties are new or stronger than in the Normal Network."
                                : "Switch to Viral Shock to see how the same users behave when ties get stronger.",
                     PX0, 580, PX1, 640, font_small, COL_MUTED, DT_LEFT | DT_TOP | DT_WORDBREAK);
        panel_footer(hdc, "Model: Directed weighted graph", "Edge weight = influence probability");
        return;
    }
    /* A user is selected: show everything about them. */
    fill_circle(hdc, PX0 + 20, 208, 20, blend(COL_NODE, COL_TEAL, 30));
    draw_ring(hdc, PX0 + 20, 208, 20, COL_TEAL, 2);
    buffer[0] = users[selected_user].name[0];
    buffer[1] = '\0';
    draw_text_center(hdc, buffer, PX0, 188, PX0 + 40, 228, font_node, COL_TEXT);
    draw_text(hdc, users[selected_user].name, PX0 + 52, 190, font_heading, COL_TEXT);
    draw_text(hdc, "Selected user", PX0 + 52, 216, font_small, COL_MUTED);
    draw_text(hdc, "DIRECT INFLUENCE SCORE", PX0, 242, font_small_bold, COL_MUTED);
    sprintf(buffer, "%.2f", direct_influence_score(selected_user));
    draw_text(hdc, buffer, PX0, 258, font_metric, COL_TEAL);
    sprintf(buffer, "%d", count_outgoing_edges(selected_user));
    draw_tile(hdc, PX0, 312, PX0 + 86, 370, "OUTGOING", buffer, COL_TEXT, font_heading);
    sprintf(buffer, "%d", count_incoming_edges(selected_user));
    draw_tile(hdc, PX0 + 93, 312, PX0 + 179, 370, "INCOMING", buffer, COL_TEXT, font_heading);
    sprintf(buffer, "%d", users[selected_user].promotion_cost);
    draw_tile(hdc, PX1 - 86, 312, PX1, 370, "PROMO COST", buffer, COL_AMBER, font_heading);
    /* Outgoing relationships. */
    draw_text(hdc, "OUTGOING RELATIONSHIPS", PX0, 388, font_small_bold, COL_MUTED);
    y = 410;
    shown = 0;
    for (i = 0; i < active_edge_count; i++)
    {
        if (active_edges[i].from == selected_user && shown < 5)
        {
            sprintf(value, "%.2f", active_edges[i].probability);
            draw_prob_row(hdc, y, users[active_edges[i].to].name,
                          active_edges[i].probability, value, COL_TEAL);
            y += 22;
            shown++;
        }
    }
    if (shown == 0)
    {
        draw_text(hdc, "No outgoing relationships", PX0, y, font_small, COL_MUTED);
        y += 22;
    }
    /* Incoming relationships. */
    y += 10;
    draw_text(hdc, "INCOMING RELATIONSHIPS", PX0, y, font_small_bold, COL_MUTED);
    y += 22;
    shown = 0;
    for (i = 0; i < active_edge_count; i++)
    {
        if (active_edges[i].to == selected_user && shown < 5)
        {
            sprintf(value, "%.2f", active_edges[i].probability);
            draw_prob_row(hdc, y, users[active_edges[i].from].name,
                          active_edges[i].probability, value, COL_BLUE);
            y += 22;
            shown++;
        }
    }
    if (shown == 0)
    {
        draw_text(hdc, "No incoming relationships", PX0, y, font_small, COL_MUTED);
    }
    panel_footer(hdc, "Score = sum of outgoing probabilities", "Click empty space to deselect");
}
/* 2. Influence Path */
static void draw_panel_path(HDC hdc)
{
    char buffer[96];
    char value[32];
    int i;
    int y;
    panel_header(hdc, "Influence Path", "weight = -log(probability)");
    draw_endpoint_pair(hdc, path_source, path_target, 192);
    if (path_source < 0)
    {
        draw_instruction(hdc, 264, "STEP 1", "Pick a source", "Click any user in the network.");
    }
    else if (path_target < 0)
    {
        draw_instruction(hdc, 264, "STEP 2", "Pick a target", "Click a different user.");
    }
    else if (path_status == PATH_NO_ROUTE)
    {
        fill_round(hdc, PX0, 264, PX1, 372, 12,
                   blend(COL_PANEL, COL_RED, 12), COL_RED);
        draw_text(hdc, "NO ROUTE FOUND", PX0 + 16, 276, font_small_bold, COL_RED);
        sprintf(buffer, "%s cannot reach %s", users[path_source].name,
                users[path_target].name);
        draw_text(hdc, buffer, PX0 + 16, 298, font_body_bold, COL_TEXT);
        draw_text(hdc, "No chain of relationships leads", PX0 + 16, 324, font_small, COL_MUTED);
        draw_text(hdc, "from the source to this target.", PX0 + 16, 342, font_small, COL_MUTED);
    }
    else if (path_status == PATH_OK)
    {
        draw_text(hdc, "INFLUENCE PROBABILITY", PX0, 268, font_small_bold, COL_MUTED);
        sprintf(buffer, "%.2f%%", path_probability * 100.0);
        draw_text(hdc, buffer, PX0, 284, font_metric, COL_TEAL);
        sprintf(buffer, "%d", path_length - 1);
        draw_tile(hdc, PX0, 340, PX0 + 130, 398, "HOPS", buffer, COL_TEXT, font_heading);
        sprintf(buffer, "%d", path_relaxations);
        draw_tile(hdc, PX1 - 130, 340, PX1, 398, "RELAXATIONS", buffer, COL_AMBER, font_heading);
        draw_text(hdc, "COMPLETE PATH", PX0, 416, font_small_bold, COL_MUTED);
        y = 438;
        for (i = 0; i < path_length - 1 && i < 6; i++)
        {
            double p = edge_probability(path_nodes[i], path_nodes[i + 1]);
            sprintf(buffer, "%s -> %s", users[path_nodes[i]].name,
                    users[path_nodes[i + 1]].name);
            sprintf(value, "%.2f", p);
            draw_prob_row(hdc, y, buffer, p, value, COL_TEAL);
            y += 22;
        }
        if (path_length - 1 > 6)
        {
            sprintf(buffer, "+ %d more hops", path_length - 1 - 6);
            draw_text(hdc, buffer, PX0, y, font_small, COL_MUTED);
        }
    }
    if (path_source >= 0)
    {
        draw_button(hdc, BTN_PATH_RESET, "New path", PX0, 588, PX1, 624,
                    font_body_bold, 1);
    }
    panel_notice(hdc);
    panel_footer(hdc, "Algorithm: Dijkstra", "Complexity: O(V^2 + E)");
}
/* 3. Influencer Ranking */
static void draw_panel_ranking(HDC hdc)
{
    char buffer[32];
    double top_score = ranking[0].value;
    int i;
    panel_header(hdc, "Influencer Ranking", "Score = sum of outgoing probabilities");
    for (i = 0; i < user_count; i++)
    {
        int top = 190 + i * 48;
        int user = ranking[i].id;
        double fraction = top_score > 0.0 ? ranking[i].value / top_score : 0.0;
        COLORREF medal = i == 0 ? COL_AMBER : (i == 1 ? RGB(200, 212, 226) :
                         (i == 2 ? RGB(205, 127, 80) : COL_MUTED));
        int bar_right = PX1 - 70;
        int filled = (int)((bar_right - (PX0 + 44)) * fraction);
        if (user == selected_user)
        {
            fill_round(hdc, PX0 - 6, top - 4, PX1 + 6, top + 40, 10, COL_CARD, COL_LINE);
        }
        sprintf(buffer, "%d", i + 1);
        draw_circle(hdc, PX0 + 14, top + 17, 13, i < 3 ? medal : COL_CARD,
                    i < 3 ? medal : COL_LINE, 1);
        draw_text_center(hdc, buffer, PX0, top + 4, PX0 + 28, top + 30,
                         font_small_bold, i < 3 ? COL_DARK_TEXT : COL_MUTED);
        draw_text(hdc, users[user].name, PX0 + 44, top + 2, font_body_bold, COL_TEXT);
        sprintf(buffer, "%.2f", ranking[i].value);
        draw_text_right(hdc, buffer, PX1, top + 2, font_body_bold,
                        i < 3 ? medal : COL_TEAL);
        fill_round(hdc, PX0 + 44, top + 28, bar_right, top + 34, 3, COL_LINE, NO_COLOR);
        if (filled > 6)
        {
            fill_round(hdc, PX0 + 44, top + 28, PX0 + 44 + filled, top + 34, 3,
                       i < 3 ? medal : COL_TEAL, NO_COLOR);
        }
    }
    panel_footer(hdc, "Algorithm: Merge Sort", "Complexity: O(n log n)");
}
/* 4. Communities */
static void draw_panel_communities(HDC hdc)
{
    char buffer[160];
    char names[160];
    int block_height;
    int c;
    int i;
    int top;
    panel_header(hdc, "Communities", "Strong ties stay inside a group");
    sprintf(buffer, "k = %d", community_k);
    draw_stepper(hdc, BTN_K_MINUS, BTN_K_PLUS, 192, "NUMBER OF COMMUNITIES", buffer);
    if (notice_text[0] != '\0')
    {
        panel_notice_at(hdc, 264);
    }
    else
    {
        sprintf(buffer, "%d communities found  |  %d links merged", community_count,
                community_merges);
        draw_text(hdc, buffer, PX0, 272, font_small, COL_MUTED);
    }
    block_height = community_count <= 3 ? 84 : (community_count <= 5 ? 64 : 40);
    top = 304;
    for (c = 0; c < community_count; c++)
    {
        int members = 0;
        COLORREF color = community_colors[c % 9];
        names[0] = '\0';
        for (i = 0; i < user_count; i++)
        {
            if (community_of[i] == c)
            {
                if (members > 0)
                {
                    strcat(names, ", ");
                }
                strcat(names, users[i].name);
                members++;
            }
        }
        {
            int compact = (community_count > 5);
            int head_y = compact ? top + 2 : top + 7;
            int names_y = compact ? top + 17 : top + 25;
            fill_round(hdc, PX0, top, PX1, top + block_height - 5, 10, COL_CARD, COL_LINE);
            fill_rect(hdc, PX0, top + 6, PX0 + 4, top + block_height - 11, color);
            sprintf(buffer, "Community %d", c + 1);
            draw_text(hdc, buffer, PX0 + 16, head_y, font_small_bold, color);
            sprintf(buffer, "%d member%s", members, members == 1 ? "" : "s");
            draw_text_right(hdc, buffer, PX1 - 12, head_y, font_small, COL_MUTED);
            draw_text_in(hdc, names, PX0 + 16, names_y, PX1 - 12, top + block_height - 5,
                         font_small, COL_TEXT, DT_LEFT | DT_TOP | DT_WORDBREAK);
        }
        top += block_height;
    }
    panel_footer(hdc, "Algorithm: Kruskal + DSU", "Complexity: O(E log E)");
}
/* 5. Campaign Planner */
static void draw_panel_campaign(HDC hdc)
{
    char buffer[96];
    char value[32];
    int i;
    int y;
    int used_width;
    panel_header(hdc, "Campaign Planner", "Best influence within the budget");
    sprintf(buffer, "Budget = %d", campaign_budget);
    draw_stepper(hdc, BTN_BUDGET_MINUS, BTN_BUDGET_PLUS, 192, "CAMPAIGN BUDGET", buffer);
    sprintf(buffer, "%d", campaign_total_cost);
    draw_tile(hdc, PX0, 270, PX0 + 130, 328, "TOTAL COST", buffer, COL_AMBER, font_heading);
    sprintf(buffer, "%d", campaign_total_value);
    draw_tile(hdc, PX1 - 130, 270, PX1, 328, "TOTAL INFLUENCE", buffer, COL_TEAL, font_heading);
    /* Budget usage bar. */
    used_width = (int)((PX1 - PX0) * campaign_total_cost / campaign_budget);
    fill_round(hdc, PX0, 338, PX1, 346, 4, COL_LINE, NO_COLOR);
    if (used_width > 8)
    {
        fill_round(hdc, PX0, 338, PX0 + used_width, 346, 4, COL_AMBER, NO_COLOR);
    }
    sprintf(buffer, "Budget used: %d of %d", campaign_total_cost, campaign_budget);
    draw_text(hdc, buffer, PX0, 352, font_small, COL_MUTED);
    draw_text(hdc, "SELECTED USERS", PX0, 380, font_small_bold, COL_MUTED);
    y = 402;
    for (i = 0; i < user_count; i++)
    {
        if (campaign_selected[i])
        {
            fill_round(hdc, PX0, y, PX1, y + 23, 8, COL_CARD, NO_COLOR);
            fill_circle(hdc, PX0 + 12, y + 11, 4, COL_AMBER);
            draw_text(hdc, users[i].name, PX0 + 26, y + 4, font_small_bold, COL_TEXT);
            sprintf(value, "cost %d", users[i].promotion_cost);
            draw_text(hdc, value, PX0 + 108, y + 4, font_small, COL_MUTED);
            sprintf(value, "+%d", campaign_value[i]);
            draw_text_right(hdc, value, PX1 - 10, y + 4, font_small_bold, COL_TEAL);
            y += 25;
        }
    }
    if (campaign_total_cost == 0)
    {
        draw_text(hdc, "Budget too small to promote anyone.", PX0, y, font_small, COL_MUTED);
    }
    panel_notice(hdc);
    panel_footer(hdc, "Algorithm: 0/1 Knapsack", "Complexity: O(nW)");
}
/* 6. Capacity & Bottleneck */
static void draw_panel_capacity(HDC hdc)
{
    char buffer[96];
    char value[32];
    int i;
    int y;
    int verified = (max_flow_value == min_cut_value);
    panel_header(hdc, "Capacity & Bottleneck", "capacity = round(probability x 100)");
    draw_endpoint_pair(hdc, flow_source, flow_target, 192);
    if (flow_source < 0)
    {
        draw_instruction(hdc, 264, "STEP 1", "Pick a source", "Click any user in the network.");
    }
    else if (flow_target < 0)
    {
        draw_instruction(hdc, 264, "STEP 2", "Pick a target", "Click a different user.");
    }
    else if (flow_status == FLOW_OK)
    {
        sprintf(buffer, "%d", max_flow_value);
        draw_tile(hdc, PX0, 264, PX0 + 130, 340, "MAXIMUM FLOW", buffer, COL_TEAL, font_metric);
        sprintf(buffer, "%d", min_cut_value);
        draw_tile(hdc, PX1 - 130, 264, PX1, 340, "MINIMUM CUT", buffer, COL_AMBER, font_metric);
        /* Max Flow = Min Cut verification. */
        fill_round(hdc, PX0, 352, PX1, 382, 8,
                   blend(COL_PANEL, verified ? COL_TEAL : COL_RED, 12),
                   verified ? COL_TEAL : COL_RED);
        draw_check(hdc, PX0 + 12, 360, verified ? COL_TEAL : COL_RED);
        sprintf(buffer, "Max Flow = Min Cut  (%d = %d)", max_flow_value, min_cut_value);
        draw_text(hdc, buffer, PX0 + 36, 359, font_small_bold, verified ? COL_TEAL : COL_RED);
        sprintf(buffer, "%d", flow_augmentations);
        draw_tile(hdc, PX0, 394, PX0 + 130, 452, "AUGMENTATIONS", buffer, COL_TEXT, font_heading);
        sprintf(buffer, "%d", min_cut_count);
        draw_tile(hdc, PX1 - 130, 394, PX1, 452, "CUT EDGES", buffer, COL_TEXT, font_heading);
        if (min_cut_count == 0)
        {
            draw_text_in(hdc, "No bottleneck: the target cannot be reached, so no flow can pass.",
                         PX0, 468, PX1, 530, font_small, COL_AMBER,
                         DT_LEFT | DT_TOP | DT_WORDBREAK);
        }
        else
        {
            draw_text(hdc, "BOTTLENECK RELATIONSHIPS", PX0, 468, font_small_bold, COL_MUTED);
            y = 490;
            for (i = 0; i < min_cut_count && i < 4; i++)
            {
                int capacity = flow_capacity[min_cut_from[i]][min_cut_to[i]];
                sprintf(buffer, "%s -> %s", users[min_cut_from[i]].name,
                        users[min_cut_to[i]].name);
                sprintf(value, "%d", capacity);
                draw_prob_row(hdc, y, buffer, capacity / 100.0, value, COL_AMBER);
                y += 22;
            }
            if (min_cut_count > 4)
            {
                sprintf(buffer, "+ %d more cut edges", min_cut_count - 4);
                draw_text(hdc, buffer, PX0, y, font_small, COL_MUTED);
            }
        }
    }
    if (flow_source >= 0)
    {
        draw_button(hdc, BTN_FLOW_RESET, "New flow query", PX0, 588, PX1, 624,
                    font_body_bold, 1);
    }
    panel_notice(hdc);
    panel_footer(hdc, "Algorithm: Ford-Fulkerson / Max Flow", "BFS augmenting paths, then min cut");
}
/* 7. Post Search (center view + right panel) */
static void draw_search_view(HDC hdc)
{
    int hit[MAX_TEXT];
    int char_width;
    int per_line;
    int n = (int)strlen(search_text);
    int m = (int)strlen(search_pattern);
    int i;
    int k;
    int cell_width;
    SIZE size;
    draw_canvas_title(hdc, "Post / Hashtag Search",
                      "Edit the post or the pattern - KMP rescans instantly.");
    /* Input labels and frames (the edit controls sit on top of these). */
    draw_text(hdc, "POST / MESSAGE", 272, 172, font_small_bold, COL_MUTED);
    fill_round(hdc, 268, 192, 924, 268, 10, COL_EDIT_BG, COL_LINE);
    draw_text(hdc, "HASHTAG / PATTERN", 272, 282, font_small_bold, COL_MUTED);
    fill_round(hdc, 268, 302, 644, 342, 10, COL_EDIT_BG, COL_LINE);
    draw_button(hdc, BTN_ANALYZE, "Analyze", 656, 302, 786, 342, font_body_bold, 1);
    draw_button(hdc, BTN_SAMPLE_POST, "Next sample", 798, 302, 924, 342, font_body, 0);
    /* Match view: the post with every match highlighted. */
    fill_round(hdc, 264, 358, 928, 516, 12, COL_CARD, COL_LINE);
    draw_text(hdc, "MATCH VIEW", 284, 370, font_small_bold, COL_TEAL);
    fill_circle(hdc, 700, 378, 5, COL_TEAL);
    draw_text(hdc, "match", 710, 370, font_small, COL_MUTED);
    fill_circle(hdc, 774, 378, 5, COL_AMBER);
    draw_text(hdc, "overlap", 784, 370, font_small, COL_MUTED);
    SelectObject(hdc, font_mono);
    GetTextExtentPoint32A(hdc, "M", 1, &size);
    char_width = size.cx;
    per_line = (928 - 284 - 20) / char_width;
    for (i = 0; i < MAX_TEXT; i++)
    {
        hit[i] = 0;
    }
    if (search_status == SEARCH_OK)
    {
        for (i = 0; i < kmp_match_count; i++)
        {
            for (k = 0; k < m; k++)
            {
                hit[kmp_matches[i] + k]++;
            }
        }
    }
    if (n == 0)
    {
        draw_text(hdc, "(empty post)", 284, 404, font_mono, COL_MUTED);
    }
    for (i = 0; i < n; i++)
    {
        int x = 284 + (i % per_line) * char_width;
        int y = 400 + (i / per_line) * 26;
        char one[2];
        one[0] = search_text[i];
        one[1] = '\0';
        if (hit[i] >= 2)
        {
            fill_rect(hdc, x, y, x + char_width, y + 22, blend(COL_CARD, COL_AMBER, 45));
        }
        else if (hit[i] == 1)
        {
            fill_rect(hdc, x, y, x + char_width, y + 22, blend(COL_CARD, COL_TEAL, 40));
        }
        draw_text(hdc, one, x, y + 1, font_mono, hit[i] > 0 ? COL_TEXT : COL_MUTED);
    }
    /* LPS table: the heart of KMP. */
    fill_round(hdc, 264, 532, 928, 650, 12, COL_CARD, COL_LINE);
    draw_text(hdc, "KMP FAILURE TABLE (LPS)", 284, 544, font_small_bold, COL_TEAL);
    draw_text_right(hdc, "longest prefix that is also a suffix", 908, 544,
                    font_small, COL_MUTED);
    if (lps_length == 0)
    {
        draw_text(hdc, "The table appears once the pattern and post are valid.",
                  284, 590, font_small, COL_MUTED);
    }
    else
    {
        cell_width = lps_length > 18 ? 34 : 36;
        for (i = 0; i < lps_length && i < 17; i++)
        {
            char one[8];
            int x = 284 + i * cell_width;
            fill_round(hdc, x, 572, x + cell_width - 4, 598, 6, COL_EDIT_BG, NO_COLOR);
            fill_round(hdc, x, 602, x + cell_width - 4, 628, 6,
                       lps_table[i] > 0 ? blend(COL_CARD, COL_TEAL, 35) : COL_EDIT_BG,
                       NO_COLOR);
            one[0] = search_pattern[i];
            one[1] = '\0';
            draw_text_center(hdc, one, x, 572, x + cell_width - 4, 598, font_mono, COL_TEXT);
            sprintf(one, "%d", lps_table[i]);
            draw_text_center(hdc, one, x, 602, x + cell_width - 4, 628,
                             font_small_bold, lps_table[i] > 0 ? COL_TEAL : COL_MUTED);
        }
    }
    /* Explanation for the viva. */
    fill_round(hdc, 264, 664, 928, 740, 12, COL_PANEL, COL_LINE);
    draw_text(hdc, "How it works", 284, 674, font_small_bold, COL_TEAL);
    draw_text_in(hdc,
                 "The pattern is pre-processed into the LPS table. While scanning, a mismatch "
                 "falls back inside the pattern, never in the text, so every post character is "
                 "visited only once. Matching is case-insensitive.",
                 284, 694, 908, 738, font_small, COL_MUTED, DT_LEFT | DT_TOP | DT_WORDBREAK);
}
static void draw_panel_search(HDC hdc)
{
    char buffer[96];
    const char *message = "";
    COLORREF message_color = COL_MUTED;
    int i;
    panel_header(hdc, "Post Search", "Find hashtags with KMP");
    sprintf(buffer, "%d", kmp_match_count);
    draw_tile(hdc, PX0, 192, PX0 + 130, 268, "MATCHES", buffer, COL_TEAL, font_metric);
    sprintf(buffer, "%d", kmp_comparisons);
    draw_tile(hdc, PX1 - 130, 192, PX1, 268, "COMPARISONS", buffer, COL_AMBER, font_metric);
    sprintf(buffer, "%d", (int)strlen(search_text));
    draw_tile(hdc, PX0, 280, PX0 + 130, 338, "POST LENGTH", buffer, COL_TEXT, font_heading);
    sprintf(buffer, "%d", (int)strlen(search_pattern));
    draw_tile(hdc, PX1 - 130, 280, PX1, 338, "PATTERN LENGTH", buffer, COL_TEXT, font_heading);
    draw_text(hdc, "MATCH POSITIONS (index from 0)", PX0, 356, font_small_bold, COL_MUTED);
    if (kmp_match_count == 0)
    {
        draw_text(hdc, "none", PX0, 380, font_small, COL_MUTED);
    }
    for (i = 0; i < kmp_match_count && i < 15; i++)
    {
        int column = i % 5;
        int row = i / 5;
        int left = PX0 + column * 55;
        int top = 378 + row * 30;
        sprintf(buffer, "%d", kmp_matches[i]);
        fill_round(hdc, left, top, left + 50, top + 24, 8,
                   blend(COL_CARD, COL_TEAL, 22), COL_TEAL);
        draw_text_center(hdc, buffer, left, top, left + 50, top + 24,
                         font_small_bold, COL_TEAL);
    }
    if (kmp_match_count > 15)
    {
        sprintf(buffer, "+ %d more", kmp_match_count - 15);
        draw_text(hdc, buffer, PX0, 470, font_small, COL_MUTED);
    }
    switch (search_status)
    {
        case SEARCH_EMPTY_PATTERN:
            message = "Pattern is empty. Type a hashtag or word to search for.";
            message_color = COL_AMBER;
            break;
        case SEARCH_EMPTY_TEXT:
            message = "The post is empty. Type a message to search in.";
            message_color = COL_AMBER;
            break;
        case SEARCH_TOO_LONG:
            message = "Pattern is longer than the post, so no match is possible.";
            message_color = COL_AMBER;
            break;
        case SEARCH_OK:
            if (kmp_match_count == 0)
            {
                message = "No match found. KMP still scanned the post once.";
                message_color = COL_MUTED;
            }
            else
            {
                message = "Matches found. Overlapping matches are counted too.";
                message_color = COL_TEAL;
            }
            break;
        default:
            break;
    }
    fill_round(hdc, PX0, 508, PX1, 580, 10, COL_CARD, message_color);
    draw_text_in(hdc, message, PX0 + 14, 508, PX1 - 14, 580, font_small,
                 message_color, DT_LEFT | DT_VCENTER | DT_WORDBREAK);
    panel_footer(hdc, "Algorithm: KMP", "Complexity: O(n + m)");
}
/* 8. Huffman Compression (center view + right panel) */
static void draw_compression_view(HDC hdc)
{
    char buffer[96];
    int bar_left = 392;
    int bar_full = 380;
    int compressed_width;
    int i;
    draw_canvas_title(hdc, "Huffman Compression",
                      "Edit the text - frequent characters get shorter codes.");
    draw_text(hdc, "TEXT TO COMPRESS", 272, 172, font_small_bold, COL_MUTED);
    fill_round(hdc, 268, 192, 924, 268, 10, COL_EDIT_BG, COL_LINE);
    draw_button(hdc, BTN_COMPRESS, "Compress", 268, 280, 398, 318, font_body_bold, 1);
    draw_button(hdc, BTN_SAMPLE_TEXT, "Next sample", 410, 280, 536, 318, font_body, 0);
    /* Size comparison bars. */
    fill_round(hdc, 264, 332, 928, 456, 12, COL_CARD, COL_LINE);
    draw_text(hdc, "SIZE COMPARISON", 284, 344, font_small_bold, COL_TEAL);
    draw_text(hdc, "Original", 284, 374, font_body, COL_MUTED);
    fill_round(hdc, bar_left, 376, bar_left + bar_full, 392, 6, blend(COL_CARD, COL_BLUE, 55), NO_COLOR);
    sprintf(buffer, "%d bits", huff_original_bits);
    draw_text_right(hdc, buffer, 908, 374, font_body_bold, COL_BLUE);
    draw_text(hdc, "Compressed", 284, 406, font_body, COL_MUTED);
    fill_round(hdc, bar_left, 408, bar_left + bar_full, 424, 6, COL_EDIT_BG, NO_COLOR);
    if (compression_status == COMP_OK && huff_original_bits > 0)
    {
        compressed_width = (int)((double)bar_full * huff_compressed_bits / huff_original_bits);
        compressed_width = clamp_int(compressed_width, 12, bar_full);
        fill_round(hdc, bar_left, 408, bar_left + compressed_width, 424, 6, COL_TEAL, NO_COLOR);
    }
    sprintf(buffer, "%d bits", huff_compressed_bits);
    draw_text_right(hdc, buffer, 908, 406, font_body_bold, COL_TEAL);
    /* Code table. */
    fill_round(hdc, 264, 472, 928, 740, 12, COL_CARD, COL_LINE);
    draw_text(hdc, "HUFFMAN CODES", 284, 484, font_small_bold, COL_TEAL);
    draw_text_right(hdc, "most frequent character first", 908, 484, font_small, COL_MUTED);
    if (compression_status != COMP_OK)
    {
        draw_text(hdc, "Type some text above to generate codes.", 284, 540,
                  font_body, COL_MUTED);
        return;
    }
    for (i = 0; i < huff_distinct && i < 12; i++)
    {
        int symbol = huff_order[i].id;
        int column = i / 6;
        int row = i % 6;
        int x = 284 + column * 330;
        int y = 512 + row * 30;
        char label[8];
        if (symbol == ' ')
        {
            strcpy(label, "SPC");
        }
        else if (symbol > 32 && symbol < 127)
        {
            label[0] = (char)symbol;
            label[1] = '\0';
        }
        else
        {
            strcpy(label, "?");
        }
        fill_round(hdc, x, y, x + 40, y + 25, 7, COL_EDIT_BG, COL_LINE);
        draw_text_center(hdc, label, x, y, x + 40, y + 25, font_mono, COL_TEXT);
        sprintf(buffer, "x%d", huff_frequency[symbol]);
        draw_text(hdc, buffer, x + 52, y + 5, font_small, COL_MUTED);
        draw_text(hdc, huff_code[symbol], x + 104, y + 2, font_mono, COL_TEAL);
    }
    if (huff_distinct > 12)
    {
        sprintf(buffer, "+ %d more characters", huff_distinct - 12);
        draw_text(hdc, buffer, 284, 694, font_small, COL_MUTED);
    }
    draw_text(hdc, "ENCODED PREVIEW", 284, 716, font_small_bold, COL_MUTED);
    sprintf(buffer, "%s%s", huff_preview, huff_preview_truncated ? "..." : "");
    draw_text(hdc, buffer, 420, 713, font_mono, COL_TEAL);
}
static void draw_panel_compression(HDC hdc)
{
    char buffer[96];
    const char *message = "Frequent characters get short codes, rare ones get long codes.";
    COLORREF message_color = COL_MUTED;
    double reduction = 0.0;
    panel_header(hdc, "Compression", "Huffman coding results");
    if (compression_status == COMP_OK && huff_original_bits > 0)
    {
        reduction = 100.0 * (1.0 - (double)huff_compressed_bits / huff_original_bits);
    }
    sprintf(buffer, "%d", huff_original_bits);
    draw_tile(hdc, PX0, 192, PX0 + 130, 252, "ORIGINAL BITS", buffer, COL_BLUE, font_heading);
    sprintf(buffer, "%d", huff_compressed_bits);
    draw_tile(hdc, PX1 - 130, 192, PX1, 252, "COMPRESSED BITS", buffer, COL_TEAL, font_heading);
    fill_round(hdc, PX0, 264, PX1, 350, 12, COL_CARD, COL_LINE);
    draw_text(hdc, "REDUCTION", PX0 + 16, 274, font_small_bold, COL_MUTED);
    sprintf(buffer, "%.1f%%", reduction);
    draw_text(hdc, buffer, PX0 + 16, 294, font_metric, reduction > 0.0 ? COL_TEAL : COL_MUTED);
    sprintf(buffer, "%d", huff_distinct);
    draw_tile(hdc, PX0, 362, PX0 + 130, 422, "DISTINCT CHARS", buffer, COL_TEXT, font_heading);
    sprintf(buffer, "%d", (int)strlen(compression_text));
    draw_tile(hdc, PX1 - 130, 362, PX1, 422, "CHARACTERS", buffer, COL_TEXT, font_heading);
    if (compression_status == COMP_EMPTY)
    {
        message = "Text is empty. Type something to compress.";
        message_color = COL_AMBER;
    }
    else if (compression_status == COMP_OK && huff_distinct == 1)
    {
        message = "Only one distinct character: Huffman still needs 1 bit for it.";
        message_color = COL_AMBER;
    }
    fill_round(hdc, PX0, 438, PX1, 512, 10, COL_CARD, message_color);
    draw_text_in(hdc, message, PX0 + 14, 438, PX1 - 14, 512, font_small,
                 message_color, DT_LEFT | DT_VCENTER | DT_WORDBREAK);
    draw_text(hdc, "Original  = characters x 8 bits", PX0, 534, font_small, COL_MUTED);
    draw_text(hdc, "Compressed = sum(frequency x code length)", PX0, 554, font_small, COL_MUTED);
    panel_footer(hdc, "Algorithm: Huffman Coding", "Complexity: O(n + k^2), k = distinct chars");
}
/* Choose center view + right panel for current screen */
static void draw_center(HDC hdc)
{
    static const char *hints[SCREEN_COUNT] =
    {
        "Click a user to see their relationships.",
        "Click a SOURCE user, then a TARGET user.",
        "Bigger nodes have a higher influence score.",
        "Same outline color = same community.",
        "Gold users are chosen by Knapsack within the budget.",
        "Click a SOURCE user, then a TARGET user. Amber = minimum cut."
    };
    draw_canvas_background(hdc);
    if (current_screen == SCREEN_SEARCH)
    {
        draw_search_view(hdc);
        return;
    }
    if (current_screen == SCREEN_COMPRESSION)
    {
        draw_compression_view(hdc);
        return;
    }
    if (current_screen == SCREEN_PATH && path_status == PATH_OK)
    {
        draw_canvas_title(hdc, nav_labels[current_screen],
                          "Route calculated. Click any user to start a new path.");
    }
    else if (current_screen == SCREEN_PATH && path_source >= 0 && path_target < 0)
    {
        draw_canvas_title(hdc, nav_labels[current_screen],
                          "Source chosen. Now click a different TARGET user.");
    }
    else
    {
        draw_canvas_title(hdc, nav_labels[current_screen], hints[current_screen]);
    }
    draw_network(hdc);
}
static void draw_right_panel(HDC hdc)
{
    switch (current_screen)
    {
        case SCREEN_OVERVIEW:    draw_panel_overview(hdc);    break;
        case SCREEN_PATH:        draw_panel_path(hdc);        break;
        case SCREEN_RANKING:     draw_panel_ranking(hdc);     break;
        case SCREEN_COMMUNITIES: draw_panel_communities(hdc); break;
        case SCREEN_CAMPAIGN:    draw_panel_campaign(hdc);    break;
        case SCREEN_CAPACITY:    draw_panel_capacity(hdc);    break;
        case SCREEN_SEARCH:      draw_panel_search(hdc);      break;
        case SCREEN_COMPRESSION: draw_panel_compression(hdc); break;
    }
}
/* Paint everything into an off-screen bitmap, then copy it (no flicker). */
static void paint_window(HDC window_dc)
{
    HDC hdc = CreateCompatibleDC(window_dc);
    HBITMAP bitmap = CreateCompatibleBitmap(window_dc, WIN_W, WIN_H);
    HGDIOBJ old_bitmap = SelectObject(hdc, bitmap);
    button_count = 0;
    fill_rect(hdc, 0, 0, WIN_W, WIN_H, COL_BG);
    draw_header(hdc);
    draw_sidebar(hdc);
    draw_center(hdc);
    draw_right_panel(hdc);
    draw_status_strip(hdc);
    BitBlt(window_dc, 0, 0, WIN_W, WIN_H, hdc, 0, 0, SRCCOPY);
    SelectObject(hdc, old_bitmap);
    DeleteObject(bitmap);
    DeleteDC(hdc);
}
/*  SECTION 15: MOUSE / INPUT HANDLING */
/* Copy an edit box into a C string; line breaks become spaces. */
static void read_edit_text(HWND edit, char *buffer, int max_size)
{
    int i;
    GetWindowTextA(edit, buffer, max_size);
    for (i = 0; buffer[i] != '\0'; i++)
    {
        if (buffer[i] == '\r' || buffer[i] == '\n' || buffer[i] == '\t')
        {
            buffer[i] = ' ';
        }
    }
}
static void run_search_from_edits(void)
{
    read_edit_text(edit_post, search_text, MAX_TEXT + 1);
    read_edit_text(edit_pattern, search_pattern, MAX_PATTERN + 1);
    search_post();
}
static void run_compression_from_edit(void)
{
    read_edit_text(edit_compress, compression_text, MAX_TEXT + 1);
    compress_text();
}
/* Show only the edit boxes that belong to the current screen. */
static void update_edit_visibility(void)
{
    int show_search = (current_screen == SCREEN_SEARCH);
    int show_compress = (current_screen == SCREEN_COMPRESSION);
    ShowWindow(edit_post, show_search ? SW_SHOW : SW_HIDE);
    ShowWindow(edit_pattern, show_search ? SW_SHOW : SW_HIDE);
    ShowWindow(edit_compress, show_compress ? SW_SHOW : SW_HIDE);
}
static void switch_screen(HWND hwnd, Screen screen)
{
    current_screen = screen;
    notice_text[0] = '\0';
    update_edit_visibility();
    SetFocus(hwnd);
    InvalidateRect(hwnd, NULL, FALSE);
}
static void switch_scenario(int use_shock)
{
    shock_mode = use_shock;
    notice_text[0] = '\0';
    recalculate_everything();       /* rerun every algorithm on the new graph */
}
static void change_community_k(int delta)
{
    int wanted = community_k + delta;
    if (wanted < MIN_COMMUNITIES || wanted > user_count)
    {
        sprintf(notice_text, "k must stay between %d and %d.", MIN_COMMUNITIES, user_count);
        return;
    }
    notice_text[0] = '\0';
    community_k = wanted;
    detect_communities();
}
static void change_budget(int delta)
{
    int wanted = campaign_budget + delta;

    if (wanted < MIN_BUDGET || wanted > MAX_BUDGET)
    {
        sprintf(notice_text, "Budget must stay between %d and %d.", MIN_BUDGET, MAX_BUDGET);
        return;
    }
    notice_text[0] = '\0';
    campaign_budget = wanted;
    plan_campaign();
}
static void reset_path_selection(void)
{
    path_source = -1;
    path_target = -1;
    path_status = PATH_IDLE;
    notice_text[0] = '\0';
}
static void reset_flow_selection(void)
{
    flow_source = -1;
    flow_target = -1;
    flow_status = FLOW_IDLE;
    notice_text[0] = '\0';
}
/* First click = source, second different click = target. */
static void handle_node_click(int node)
{
    notice_text[0] = '\0';
    if (current_screen == SCREEN_PATH)
    {
        if (path_source < 0 || path_target >= 0)
        {
            path_source = node;               /* start a new selection */
            path_target = -1;
            path_status = PATH_IDLE;
        }
        else if (node == path_source)
        {
            strcpy(notice_text, "Source and target must be different users.");
        }
        else
        {
            path_target = node;
            calculate_influence_path(path_source, path_target);
        }
    }
    else if (current_screen == SCREEN_CAPACITY)
    {
        if (flow_source < 0 || flow_target >= 0)
        {
            flow_source = node;
            flow_target = -1;
            flow_status = FLOW_IDLE;
        }
        else if (node == flow_source)
        {
            strcpy(notice_text, "Source and target must be different users.");
        }
        else
        {
            flow_target = node;
            calculate_capacity(flow_source, flow_target);
        }
    }
    else
    {
        selected_user = node;
    }
}
static int find_node_at(int x, int y)
{
    int i;
    if (current_screen == SCREEN_SEARCH || current_screen == SCREEN_COMPRESSION)
    {
        return -1;
    }
    for (i = 0; i < user_count; i++)
    {
        int dx = x - users[i].x;
        int dy = y - users[i].y;
        if (dx * dx + dy * dy <= 30 * 30)
        {
            return i;
        }
    }
    return -1;
}
static int find_button_at(int x, int y)
{
    int i;
    for (i = 0; i < button_count; i++)
    {
        if (x >= buttons[i].area.left && x < buttons[i].area.right &&
            y >= buttons[i].area.top && y < buttons[i].area.bottom)
        {
            return buttons[i].id;
        }
    }
    return -1;
}
static void handle_button_click(HWND hwnd, int id)
{
    if (id >= BTN_NAV_FIRST && id < BTN_NAV_FIRST + SCREEN_COUNT)
    {
        switch_screen(hwnd, (Screen)(id - BTN_NAV_FIRST));
        return;
    }
    switch (id)
    {
        case BTN_SCENARIO_NORMAL:  switch_scenario(0);       break;
        case BTN_SCENARIO_SHOCK:   switch_scenario(1);       break;
        case BTN_K_MINUS:          change_community_k(-1);   break;
        case BTN_K_PLUS:           change_community_k(1);    break;
        case BTN_BUDGET_MINUS:     change_budget(-1);        break;
        case BTN_BUDGET_PLUS:      change_budget(1);         break;
        case BTN_PATH_RESET:       reset_path_selection();   break;
        case BTN_FLOW_RESET:       reset_flow_selection();   break;
        case BTN_ANALYZE:          run_search_from_edits();  break;
        case BTN_COMPRESS:         run_compression_from_edit(); break;
        case BTN_SAMPLE_POST:
            sample_post_index = (sample_post_index + 1) % 4;
            SetWindowTextA(edit_post, sample_posts[sample_post_index][0]);
            SetWindowTextA(edit_pattern, sample_posts[sample_post_index][1]);
            break;
        case BTN_SAMPLE_TEXT:
            sample_text_index = (sample_text_index + 1) % 4;
            SetWindowTextA(edit_compress, sample_texts[sample_text_index]);
            break;
        default:
            break;
    }
}
static void handle_mouse_click(HWND hwnd, int x, int y)
{
    int button = find_button_at(x, y);
    int node;
    SetFocus(hwnd);                     /* leave any edit box */
    if (button >= 0)
    {
        handle_button_click(hwnd, button);
        return;
    }
    node = find_node_at(x, y);
    if (node >= 0)
    {
        handle_node_click(node);
    }
    else if (current_screen == SCREEN_OVERVIEW &&
             x > CANVAS_L && x < CANVAS_R && y > CANVAS_T && y < CANVAS_B)
    {
        selected_user = -1;             /* click empty space to deselect */
    }
}
/* SECTION 16: WINDOW PROCEDURE */
static HFONT make_font(int height, int weight, int italic, const char *face)
{
    return CreateFontA(height, 0, 0, 0, weight, (DWORD)italic, FALSE, FALSE,
                       DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                       CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, face);
}
static HWND make_edit(HWND parent, int id, int x, int y, int w, int h, int multiline, int max_chars)
{
    DWORD style = WS_CHILD | ES_AUTOHSCROLL;
    HWND edit;
    if (multiline)
    {
        style = WS_CHILD | ES_MULTILINE | ES_AUTOVSCROLL;
    }
    edit = CreateWindowExA(0, "EDIT", "", style, x, y, w, h, parent,
                           (HMENU)(INT_PTR)id, GetModuleHandleA(NULL), NULL);
    SendMessageA(edit, WM_SETFONT, (WPARAM)font_mono, TRUE);
    SendMessageA(edit, EM_LIMITTEXT, (WPARAM)max_chars, 0);
    return edit;
}
static LRESULT CALLBACK window_proc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
        case WM_CREATE:
            font_brand = make_font(-27, FW_BOLD, 0, "Segoe UI");
            font_sub = make_font(-14, FW_NORMAL, 1, "Segoe UI");
            font_heading = make_font(-20, FW_SEMIBOLD, 0, "Segoe UI");
            font_body = make_font(-15, FW_NORMAL, 0, "Segoe UI");
            font_body_bold = make_font(-15, FW_SEMIBOLD, 0, "Segoe UI");
            font_small = make_font(-13, FW_NORMAL, 0, "Segoe UI");
            font_small_bold = make_font(-12, FW_BOLD, 0, "Segoe UI");
            font_metric = make_font(-32, FW_SEMIBOLD, 0, "Segoe UI");
            font_node = make_font(-18, FW_BOLD, 0, "Segoe UI");
            font_mono = make_font(-16, FW_NORMAL, 0, "Consolas");
            edit_brush = CreateSolidBrush(COL_EDIT_BG);
            edit_post = make_edit(hwnd, ID_EDIT_POST, 282, 198, 630, 64, 1, MAX_TEXT);
            edit_pattern = make_edit(hwnd, ID_EDIT_PATTERN, 282, 310, 350, 24, 0, MAX_PATTERN);
            edit_compress = make_edit(hwnd, ID_EDIT_COMPRESS, 282, 198, 630, 64, 1, MAX_TEXT);
            SetWindowTextA(edit_post, sample_posts[0][0]);
            SetWindowTextA(edit_pattern, sample_posts[0][1]);
            SetWindowTextA(edit_compress, sample_texts[0]);
            run_search_from_edits();
            run_compression_from_edit();
            update_edit_visibility();
            ui_ready = 1;
            return 0;
        case WM_COMMAND:
            /* Typing in an edit box re-runs KMP / Huffman immediately. */
            if (ui_ready && HIWORD(wParam) == EN_CHANGE)
            {
                if (LOWORD(wParam) == ID_EDIT_POST || LOWORD(wParam) == ID_EDIT_PATTERN)
                {
                    run_search_from_edits();
                }
                else if (LOWORD(wParam) == ID_EDIT_COMPRESS)
                {
                    run_compression_from_edit();
                }
                InvalidateRect(hwnd, NULL, FALSE);
            }
            return 0;
        case WM_CTLCOLOREDIT:
            SetTextColor((HDC)wParam, COL_TEXT);
            SetBkColor((HDC)wParam, COL_EDIT_BG);
            return (LRESULT)edit_brush;
        case WM_PAINT:
        {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            paint_window(hdc);
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_ERASEBKGND:
            return 1;
        case WM_MOUSEMOVE:
        {
            int x = (short)LOWORD(lParam);
            int y = (short)HIWORD(lParam);
            int new_button = find_button_at(x, y);
            int new_node = find_node_at(x, y);
            if (new_button != hover_button || new_node != hover_node)
            {
                hover_button = new_button;
                hover_node = new_node;
                InvalidateRect(hwnd, NULL, FALSE);
            }
            return 0;
        }
        case WM_SETCURSOR:
            if (LOWORD(lParam) == HTCLIENT && (hover_button >= 0 || hover_node >= 0))
            {
                SetCursor(LoadCursor(NULL, IDC_HAND));
                return TRUE;
            }
            break;
        case WM_LBUTTONDOWN:
            handle_mouse_click(hwnd, (short)LOWORD(lParam), (short)HIWORD(lParam));
            InvalidateRect(hwnd, NULL, FALSE);
            return 0;
        case WM_KEYDOWN:
            if (wParam == VK_ESCAPE)
            {
                reset_path_selection();
                reset_flow_selection();
                selected_user = -1;
                InvalidateRect(hwnd, NULL, FALSE);
            }
            return 0;
        case WM_DESTROY:
            DeleteObject(font_brand);
            DeleteObject(font_sub);
            DeleteObject(font_heading);
            DeleteObject(font_body);
            DeleteObject(font_body_bold);
            DeleteObject(font_small);
            DeleteObject(font_small_bold);
            DeleteObject(font_metric);
            DeleteObject(font_node);
            DeleteObject(font_mono);
            DeleteObject(edit_brush);
            PostQuitMessage(0);
            return 0;
        default:
            break;
    }
    return DefWindowProcA(hwnd, message, wParam, lParam);
}
/* SECTION 17: WINMAIN */
int WINAPI WinMain(HINSTANCE instance, HINSTANCE previous, LPSTR command_line, int show)
{
    WNDCLASSEXA wc;
    HWND hwnd;
    MSG message;
    RECT frame;
    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX |
                  WS_CLIPCHILDREN;
    int screen_w;
    int screen_h;
    int left;
    int top;
    (void)previous;
    (void)command_line;
    /* Ask Windows for crisp text on scaled displays. Looked up at run time
     * so older MinGW headers / libraries do not matter.
     */
    {
        typedef BOOL (WINAPI *DpiFunction)(void);
        DpiFunction set_dpi_aware;
        FARPROC found = GetProcAddress(GetModuleHandleA("user32.dll"),
                                       "SetProcessDPIAware");
        if (found != NULL)
        {
            memcpy(&set_dpi_aware, &found, sizeof(set_dpi_aware));
            set_dpi_aware();
        }
    }
    recalculate_everything();           /* run all algorithms once at start */
    memset(&wc, 0, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = window_proc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.lpszClassName = "InfluencePulseWindow";
    if (!RegisterClassExA(&wc))
    {
        return 1;
    }
    /* Client area should be exactly WIN_W x WIN_H. */
    frame.left = 0;
    frame.top = 0;
    frame.right = WIN_W;
    frame.bottom = WIN_H;
    AdjustWindowRect(&frame, style, FALSE);
    screen_w = GetSystemMetrics(SM_CXSCREEN);
    screen_h = GetSystemMetrics(SM_CYSCREEN);
    left = (screen_w - (frame.right - frame.left)) / 2;
    top = (screen_h - (frame.bottom - frame.top)) / 2;
    if (left < 0)
    {
        left = 0;
    }
    if (top < 0)
    {
        top = 0;
    }
    hwnd = CreateWindowExA(0, wc.lpszClassName, "Influence Pulse - Social Network Decision Lab",
                           style, left, top, frame.right - frame.left,
                           frame.bottom - frame.top, NULL, NULL, instance, NULL);
    if (hwnd == NULL)
    {
        return 1;
    }
    ShowWindow(hwnd, show);
    UpdateWindow(hwnd);
    while (GetMessageA(&message, NULL, 0, 0) > 0)
    {
        TranslateMessage(&message);
        DispatchMessageA(&message);
    }
    return (int)message.wParam;
}