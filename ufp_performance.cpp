#include "ufpartition.h"
#include <cstdint>
#include <chrono>
#include <sys/resource.h>
#include <cmath>

using namespace std;

typedef uint32_t elem_t;
const elem_t max_elem = 1e8;
const size_t merge_count = 1e8;

const size_t MB = 1024 * 1024;

vector<chrono::time_point<std::chrono::steady_clock>> start_times;

void start_timer()
{
    start_times.push_back(chrono::steady_clock::now());
}

double stop_timer()
{
    auto stop_time = chrono::steady_clock::now();
    double diff_nano = chrono::duration_cast<chrono::nanoseconds>(stop_time - start_times.back()).count();
    start_times.pop_back();
    return diff_nano / 1.e9;
}

elem_t random_elem()
{
    return rand() % max_elem;
}

pair<elem_t,elem_t> random_pair()
{
    return make_pair(random_elem(), random_elem());
}

pair<elem_t,elem_t> random_local()
{
    static const elem_t max_dist = sqrt(max_elem);
    elem_t a = random_elem();
    elem_t b = (a + (rand() % max_dist)) % max_elem;
    return make_pair(a, b);
}

pair<elem_t,elem_t> neighbors()
{
    elem_t a = random_elem();
    return make_pair(a, (a + 1) % max_elem);
}

pair<elem_t,elem_t> inc_neighbors()
{
    static elem_t next = 0;
    elem_t a = next++;
    return make_pair(a, (a + 1) % max_elem);
}

pair<elem_t,elem_t> dec_neighbors()
{
    static elem_t next = max_elem - 1;
    next = next ? next - 1 : max_elem - 1;
    return make_pair(next, (next + 1) % max_elem);
}

void run_experiment(ufpartition<elem_t> &ufp, pair<elem_t,elem_t> (*pair_gen)())
{
    // generate pairs first - not counted in running time
    // to limit memory overhead, this is done in batches
    const size_t max_batch_size = 1e5;
    vector<pair<elem_t,elem_t>> pairs;
    double merge_time = 0;
    size_t left_to_merge = merge_count;
    while (left_to_merge)
    {
        // generate pairs
        size_t batch_size = min(left_to_merge, max_batch_size);
        left_to_merge -= batch_size;
        pairs.reserve(batch_size);
        for (size_t i = 0; i < batch_size; i++)
            pairs.push_back(pair_gen());
        // time merged
        start_timer();
        for (size_t i = 0; i < batch_size; i++)
        {
            pair<elem_t,elem_t> p = pairs.back(); pairs.pop_back();
            ufp.merge(p.first, p.second);
        }
        merge_time += stop_timer();
    }
    cout << "merged " << merge_count << " sets in " << merge_time << "s" << endl;

    // time find
    start_timer();
    for (elem_t e = 0; e < max_elem; e++)
        ufp.find(e);
    cout << "found " << max_elem << " roots in " << stop_timer() << "s" << endl;
    ufp.reset(max_elem);
}

void run_alternating(ufpartition<elem_t> &ufp, pair<elem_t,elem_t> (*pair_gen)(), elem_t (*find_gen)())
{
    struct test_case
    {
        pair<elem_t,elem_t> merge_param;
        elem_t find_param;
    };
    const size_t max_batch_size = 1e5;
    vector<test_case> test_cases;
    double merge_find_time = 0;
    size_t left_to_test = merge_count;
    while (left_to_test)
    {
        // generate test cases
        size_t batch_size = min(left_to_test, max_batch_size);
        left_to_test -= batch_size;
        test_cases.reserve(batch_size);
        for (size_t i = 0; i < batch_size; i++)
            test_cases.push_back({ pair_gen(), find_gen() });
        // time merged
        start_timer();
        for (size_t i = 0; i < batch_size; i++)
        {
           test_case tc = test_cases.back(); test_cases.pop_back();
            ufp.merge(tc.merge_param.first, tc.merge_param.second);
            ufp.find(tc.find_param);
        }
        merge_find_time += stop_timer();
    }
    cout << "merged and found " << merge_count << " sets in " << merge_find_time << "s" << endl;
    ufp.reset(max_elem);
}

int main()
{
    start_timer();
    ufpartition<elem_t> ufp(max_elem);
    cout << "created " << max_elem << " elements (" << sizeof(elem_t) << " bytes each) in " << stop_timer() << "s" << endl;

    cout << "--- random merges ---" << endl;
    run_experiment(ufp, random_pair);
    cout << "--- random local ---" << endl;
    run_experiment(ufp, random_local);
    cout << "--- random neighbors ---" << endl;
    run_experiment(ufp, neighbors);
    cout << "--- increasing neighbors ---" << endl;
    run_experiment(ufp, inc_neighbors);
    cout << "--- decreasing neighbors ---" << endl;
    run_experiment(ufp, dec_neighbors);
    cout << "--- random alternating ---" << endl;
    run_alternating(ufp, random_pair, random_elem);

    // show memory consumption
    rusage usage;
    if (getrusage(RUSAGE_SELF, &usage) != -1)
        cout << "maximum memory used: " << usage.ru_maxrss / 1024 << " MB" << endl;

}
