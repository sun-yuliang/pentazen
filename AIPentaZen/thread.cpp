/*      _____                __    ______
 *     / ___ \              / /   /___  /
 *    / /__/ /___  ____  __/ /_______/ /    ____  ____
 *   / _____/ __ \/ __ \/_   _/ __  / /    / __ \/ __ \
 *  / /    /  ___/ / / / / /_/ /_/ / /____/  ___/ / / /
 * /_/     \____/_/ /_/ /___/\__,_/______/\____/_/ /_/
 *
 * PentaZen, a Gomoku/Renju playing engine developed by Sun Yuliang.
 */

#include "thread.h"
#include "tt.h"

ThreadPool Threads;

// Thread constructor initializes some thread-related stuff
Thread::Thread(size_t n)
{
    threadPtr = nullptr;
    id = n;
    searching = false;
}

// Thread destructor destroys the existing thread
Thread::~Thread()
{
    if (threadPtr != nullptr)
    {
        threadPtr->join();
        delete threadPtr;
    }
}

// Thread::start_searching() maintains a thread to search. Always destroy
// the old thread if exists and allocate a new thread to do the job.
void Thread::start_searching() 
{
    assert(!searching);

    // Destroy the existing old thread
    if (threadPtr != nullptr)
    {
        threadPtr->join();
        delete threadPtr;
    }

    // Create a new thread to search
    searching = true;
    threadPtr = new std::thread(&Thread::search, this);
}

void Thread::clear_history()
{
    for (auto &i : ss)
    {
        i.pv = nullptr;
        i.killers[0] = i.killers[1] = MOVE_NONE;
    }
    counterMoves.fill(MOVE_NONE);
}

void Thread::update_history(Move m)
{
    ss[ply].update_killers(m);

    if (bd.pieceCnt >= 1)
        counterMoves[bd.last_move(1)] = m;
}

ThreadPool::~ThreadPool()
{
    set_thread_num(0);
}

// Thread::clear_history() clears histories for each thread, usually called
// with TT clear
void ThreadPool::clear_history()
{
    for (Thread *th : *this)
        th->clear_history();
}

// ThreadPool::set_thread_num() creates/destroys thread classes to meet the
// requested thread number
void ThreadPool::set_thread_num(size_t n)
{
    // Destroy any existing thread class
    if (size() > 0)
        while (size() > 0)
        {
            delete back();
            pop_back();
        }

    // Create new thread classes
    if (n > 0)
    {
        push_back(new MainThread(0));

        while (size() < n)
            push_back(new Thread(size()));
    }
}

// ThreadPool::think_and_move() calls the main thread class to create a new
// thread for search. In main thread search, other threads will be created.
// After searching, output the result to GUI and update board in every thread.
void ThreadPool::think_and_move()
{
    assert(size() > 0);

    // Reset timer, stats and update time limits
    timer.reset();
    terminate = false;
    plyMax = DEPTH_ZERO;
    nodeCnt = 0;
    update_turn_time_limits();

    // Reset search for each thread as early as possible
    for (Thread *th : *this)
        th->reset_search();

    main()->start_searching();
}

void ThreadPool::reset()
{
    for (Thread *th : *this)
        th->bd.reset();
}

void ThreadPool::set_rule(Rule r)
{
    // TT records and histories are invalid after rule change so clear them
    if (rule != r)
    {
        TT.clear();
        clear_history();
    }

    rule = r < 2 ? r : RENJU;
}

bool ThreadPool::is_empty(Move m) const
{
    return main()->bd.is_empty(m);
}

bool ThreadPool::is_foul(Move m) const
{
    return main()->bd.is_foul(m);
}

void ThreadPool::do_move(int r, int f)
{
    for (Thread *th : *this)
        th->bd.do_move(r, f);
}

void ThreadPool::do_move(const std::string &str)
{
    for (Thread *th : *this)
        th->bd.do_move(str);
}

void ThreadPool::do_move(Move m)
{
    for (Thread *th : *this)
        th->bd.do_move(m);
}

void ThreadPool::undo_move()
{
    for (Thread *th : *this)
        th->bd.undo_move();
}

void ThreadPool::update_turn_time_limits()
{
    turnTime = std::min(timeoutMatch / 100, timeoutTurn) - 50;
    turnTimeMax = std::min(timeoutMatch / 100, timeoutTurn) - 50;
    turnTimeMin = std::min(timeoutMatch / 100, timeoutTurn) - 50;

    // turnTime = std::max(std::min((timeLeft - 10000) / 7, timeoutTurn) - 50, TimePoint(50));
    // turnTimeMax = std::max(std::min((timeLeft - 10000) / 7, timeoutTurn) - 50, TimePoint(50));
    // turnTimeMin = std::max(std::min((timeLeft - 10000) / 60, timeoutTurn) - 50, TimePoint(50));
}
