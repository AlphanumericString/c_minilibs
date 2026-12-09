#ifndef C_MINI__CB_LOG
#define C_MINI__CB_LOG

// ---
// if you are reading this, you are probably searching for a way to change the
// console lock to match your own app.
//
// define `C_MINI__MT` to make the logging path thread-safe.
// use `#define C_MINI__CONSOLE_LOCK <your var>` to override the lock used by
// the logging macros. in that case you own the lock definition.
//
// otherwise a weak `console_lock` is emitted here: every module library can
// reference it, the linker keeps a single process-wide instance, and a strong
// definition supplied by the application still wins.
// ---

// --------------------------
// | logic section          |
// --------------------------

// --------------------------
// | are we out of tests ?  |
// --------------------------

#if !defined(C_MINI__TESTS) || !defined(C_MINI__DEBUG_LEVEL) ||                \
    C_MINI__DEBUG_LEVEL == 0
#	ifndef CM_LOG
#		define CM_LOG(level, fmt, ...) (void)0;
#	endif // !CM_LOG

#	ifndef CM_DBG
#		define CM_DBG(fmt, ...) (void)0;
#	endif // !CM_DBG

#	ifndef CM_DBG_POS
#		define CM_DBG_POS(fmt, ...) (void)0;
#	endif // !CM_DBG_POS

#	ifndef CM_TODO
#		define CM_TODO(x, ...) (void)0;
#	endif //! CM__TODO
#endif     // !TESTS || !DEBUG_LVL || DEBUG_LVL==0

#ifdef C_MINI__TESTS

#	ifdef C_MINI__MT // multi thrds?

#		define C_MINI__LOG_THREADSAFE

#	endif

#	if defined(C_MINI__LOG_COLOR) &&                                          \
	    C_MINI__LOG_COLOR == 1 // colored-log output?

#		define C_MINI__LOG_L_COLOR     "\033[33m"
#		define C_MINI__LOG_D_COLOR     "\033[36;1m"
#		define C_MINI__LOG_DP_COLOR    "\033[34;0m"
#		define C_MINI__LOG_RESET_COLOR "\033[0m"

#	endif

// --------------------------
// | log define section     |
// --------------------------
// --------------------------
// |     base log funcs     |
// --------------------------

#	include <stdio.h>

#	ifdef C_MINI__LOG_THREADSAFE
// --------------------------
// |          thread vers.  |
// --------------------------

#		include <pthread.h>

#		ifndef C_MINI__CONSOLE_LOCK
#			define C_MINI__CONSOLE_LOCK console_lock
#			define C_MINI__CONSOLE_LOCK_DEFAULT
#		endif

extern pthread_mutex_t C_MINI__CONSOLE_LOCK;

// weak so that linking several module libraries still yields one lock and lets
// an application-provided strong definition override it.
#		ifdef C_MINI__CONSOLE_LOCK_DEFAULT
__attribute__((weak)) pthread_mutex_t console_lock = PTHREAD_MUTEX_INITIALIZER;
#		endif

#		ifndef CM_LOG
#			define CM_LOG(level, fmt, ...)                                    \
				do {                                                           \
					if (level > (size_t)C_MINI__DEBUG_LEVEL) break;            \
					pthread_mutex_lock(&C_MINI__CONSOLE_LOCK);                 \
					printf(C_MINI__LOG_L_COLOR "[LOG]" C_MINI__LOG_RESET_COLOR \
					                           ": %s: " fmt "\n",              \
					       __func__ __VA_OPT__(, ) __VA_ARGS__);               \
					fflush(stdout);                                            \
					pthread_mutex_unlock(&C_MINI__CONSOLE_LOCK);               \
				} while (0);
#		endif // !CM_LOG

#		ifndef CM_DBG
#			define CM_DBG(fmt, ...)                                           \
				do {                                                           \
					pthread_mutex_lock(&C_MINI__CONSOLE_LOCK);                 \
					printf(C_MINI__LOG_D_COLOR "[DBG]" C_MINI__LOG_RESET_COLOR \
					                           ": %s: " fmt "\n",              \
					       __func__ __VA_OPT__(, ) __VA_ARGS__);               \
					fflush(stdout);                                            \
					pthread_mutex_unlock(&C_MINI__CONSOLE_LOCK);               \
				} while (0);
#		endif // !CM_DBG

#	else // || non-threadsafe
// --------------------------
// |          seqe version  |
// --------------------------

#		ifndef CM_LOG
#			define CM_LOG(level, fmt, ...)                                    \
				do {                                                           \
					if (level > (size_t)C_MINI__DEBUG_LEVEL) break;            \
					printf(C_MINI__LOG_L_COLOR "[LOG]" C_MINI__LOG_RESET_COLOR \
					                           ": %s: " fmt "\n",              \
					       __func__ __VA_OPT__(, ) __VA_ARGS__);               \
					fflush(stdout);                                            \
				} while (0);
#		endif // !CM_LOG

#		ifndef CM_DBG
#			define CM_DBG(fmt, ...)                                           \
				do {                                                           \
					printf(C_MINI__LOG_D_COLOR "[DBG]" C_MINI__LOG_RESET_COLOR \
					                           ": %s: " fmt "\n",              \
					       __func__ __VA_OPT__(, ) __VA_ARGS__);               \
					fflush(stdout);                                            \
				} while (0);
#		endif // !CM_DBG

#	endif // !Threadsafe

// --------------------------
// |   derivate log functs  |
// --------------------------

#	ifndef CM_DBG_POS
#		define CM_DBG_POS                                                     \
			CM_DBG(C_MINI__LOG_DP_COLOR "[POS]" C_MINI__LOG_RESET_COLOR        \
			                            ": %s:%d %s",                          \
			       __FILE__, __LINE__, __FUNCTION__)
#	endif // !CM_DBG_POS

#	ifndef CM_TODO
#		define CM_TODO(x, ...)                                                \
			CM_LOG(C_MINI__LEVEL_ALWAYS, "%s:%d\t" C_MINI__LOG_ETODO "\t" x,   \
			       __FILE__, __LINE__ __VA_OPT__(, ) __VA_ARGS__)
#	endif //! CM__TODO

// --------------------------
// | log utils values       |
// --------------------------

// --------------------------
// |    C_MINI std log msg  |
// --------------------------

#	define C_MINI__LOG_F_PREFIX "Fail: "

#	define C_MINI__LOG_ETODO  C_MINI__LOG_F_PREFIX "Not yet implemented."
#	define C_MINI__LOG_EALLOC C_MINI__LOG_F_PREFIX "Allocation."
#	define C_MINI__LOG_EARG   C_MINI__LOG_F_PREFIX "Bad arguments."
#	define C_MINI__LOG_FAIL   C_MINI__LOG_F_PREFIX "Unspecified."

#	define C_MINI__LOG_SUCCESS "Success."

// --------------------------
// |    C_MINI log levels   |
// --------------------------

// levels
#	define C_MINI__LEVEL_INFO   4 // Success and other info
#	define C_MINI__LEVEL_WARN   3 // Bad args and other stuff
#	define C_MINI__LEVEL_ERR    2 // Internal big errors eg alloc
#	define C_MINI__LEVEL_ALWAYS 1 // Test/constant prints

#endif // !C_MINI__TESTS
#endif // !C_MINI__CB_LOG
