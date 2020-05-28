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

// Thread::start_searching() maintains a thread to search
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

// Thread::clear_history() clears histories, usually before a new game
void Thread::clear_history()
{
    for (auto &i : ss)
    {
        i.pv = nullptr;
        i.killers[0] = i.killers[1] = MOVE_NONE;
    }
    counterMove.fill(MOVE_NONE);
}

// Thread::update_history() updates histories
void Thread::update_history(Move m)
{
    ss[ply].update_killers(m);

    if (bd.pieceCnt >= 1)
        counterMove[bd.last_move(1)] = m;
}

// ThreadPool destructor
ThreadPool::~ThreadPool()
{
    set_thread_num(0);
}

// ThreadPool::set_thread_num() creates/destroys thread classes to meet the
// requested thread number
void ThreadPool::set_thread_num(size_t n)
{
    Rule r = size() > 0 ? main()->bd.rule : FREESTYLE;  // We have to save this here. Refactor may needed.

    // Destroy any existing thread class
    if (size() > 0)
        while (size() > 0)
            delete back(), pop_back();

    // Create new thread classes
    if (n > 0)
    {
        push_back(new MainThread(0));

        while (size() < n)
            push_back(new Thread(size()));
    }

    set_rule(r);
}

// ThreadPool::think_and_move() calls the main thread class to create a new
// thread for search. In main thread search, other threads will be created.
void ThreadPool::think_and_move()
{
    assert(size() > 0);

    // Must reset as early as possible
    for (Thread *th : Threads)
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
    for (Thread *th : *this)
        th->bd.set_rule(r);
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
