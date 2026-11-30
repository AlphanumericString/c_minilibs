#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>

#include "rb/round_buffer.h"

#define NB_ITEMS 10

#ifdef C_MINI__RB_THREADED

static void *producer(void *arg) {
	t_cm_rb *rb = arg;
	int      i;

	for (i = 0; i < NB_ITEMS; i++) {
		if (!rb_push_block(rb, &i)) {
			fprintf(stderr, "push failed\n");
			return ((void *)1);
		}
	}
	return (NULL);
}

static void *consumer(void *arg) {
	t_cm_rb *rb = arg;
	int      i;
	int      value;

	for (i = 0; i < NB_ITEMS; i++) {
		if (!rb_pop_block(rb, &value)) {
			fprintf(stderr, "pop failed\n");
			return ((void *)1);
		}
		printf("popped %d\n", value);
	}
	return (NULL);
}

int main(void) {
	t_cm_rb   rb = {0};
	pthread_t prod;
	pthread_t cons;
	void     *ret;
	int       rc = EXIT_SUCCESS;

	if (!rb_create(&rb, sizeof(int), NB_ITEMS)) return (EXIT_FAILURE);
	if (pthread_create(&prod, NULL, producer, &rb)) {
		rb_destroy(&rb);
		return (EXIT_FAILURE);
	}
	if (pthread_create(&cons, NULL, consumer, &rb)) {
		pthread_join(prod, NULL);
		rb_destroy(&rb);
		return (EXIT_FAILURE);
	}
	pthread_join(prod, &ret);
	if (ret) rc = EXIT_FAILURE;
	pthread_join(cons, &ret);
	if (ret) rc = EXIT_FAILURE;
	rb_destroy(&rb);
	return (rc);
}

#else

int main(void) {
	fprintf(stderr, "rebuild with CM_THREADED=1 to run the blocking example\n");
	return (EXIT_SUCCESS);
}

#endif
