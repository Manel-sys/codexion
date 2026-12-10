/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   codexion.h                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: manferre <manferre@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/03 17:57:38 by manferre          #+#    #+#             */
/*   Updated: 2026/12/10 15:20:02 by manferre         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef CODEXION_H
# define CODEXION_H

# include <stdio.h>
# include <unistd.h>
# include <string.h>
# include <stdlib.h>
# include <pthread.h>
# include <sys/time.h>
# include <limits.h>

typedef enum e_scheduler
{
	FIFO,
	EDF
}	t_scheduler;

typedef struct s_parameters
{
	int			nbr_coders;
	int			time_to_burnout;
	int			time_to_compile;
	int			time_to_debug;
	int			time_to_refactor;
	int			dongle_cooldown;
	int			compiles_required;
	t_scheduler	scheduler;
}	t_parameters;

typedef struct s_pqueue
{
	struct s_request	*array;
	int					size;
	int					capacity;
	t_scheduler			scheduler;
}	t_pqueue;

typedef struct s_dongle
{
	pthread_mutex_t	mutex;
	int				held;
	long			cooldown_end;
	struct s_pqueue	heap;
}	t_dongle;

typedef struct s_coder
{
	int				id;
	pthread_t		thread;
	t_dongle		*low;
	t_dongle		*high;
	pthread_mutex_t	mutex;
	pthread_cond_t	cond;
	int				should_recheck;
	long			last_compile;
	int				cnt_compiles;
	struct s_sim	*sim;
}	t_coder;

typedef struct s_request
{
	struct s_coder	*coder;
	long			deadline;
	unsigned long	ticket;
}	t_request;

typedef struct s_sim
{
	t_parameters	params;
	long			start_time;
	t_coder			*coders;
	t_dongle		*dongles;
	pthread_t		monitor;
	pthread_mutex_t	start_mutex;
	pthread_cond_t	start_cond;
	int				start_flag;
	pthread_mutex_t	stop_mutex;
	int				stop_flag;
	pthread_mutex_t	tickets_mutex;
	unsigned long	cnt_next_ticket;
	pthread_mutex_t	log_mutex;
}	t_sim;

// errors.c
void			ft_usage_error(const char *msg);
// parse.c
int				parse(int argc, char **argv, t_parameters *params);
// time_utils.c
long			get_curr_time(void);
void			ms_to_timespec(long ms, struct timespec *ts);
int				is_sim_stopped(t_sim *sim);
long			get_elapsed_time(t_sim *sim);
void			set_stop(t_sim *sim);
// heap_1.c
void			sift_up(t_pqueue *heap, int i);
void			sift_down(t_pqueue *heap, int i);
int				heap_push(t_pqueue *heap, t_request *req);
// heap_2.c
int				heap_init(t_pqueue *heap, int capacity, t_scheduler scheduler);
void			heap_free(t_pqueue *heap);
t_request		*heap_peek(t_pqueue *heap);
int				heap_pop(t_pqueue *heap);
// cleanup.c
void			free_dongles(t_sim *sim, int nb_heaps, int nb_mutexes);
void			free_coders(t_sim *sim, int nb_mutexes, int nb_conds);
void			destroy_mutexes(t_sim *sim, int err);
void			clean_shared_resources(t_sim *sim);
void			clean_up(t_sim *sim);
// init.c
int				init_sim(t_sim *sim, t_parameters *params);
// log.c
void			log_state(t_coder *coder, const char *msg);
void			log_burnout(t_sim *sim, t_coder *coder);
void			log_compile(t_coder *coder);
// sync.c
void			wait_for_start(t_sim *sim);
void			begin_sim(t_sim *sim);
unsigned long	take_ticket(t_sim *sim);
void			notify_coder(t_coder *coder);
// coder_take.c
int				wait_for_dongles(t_coder *coder);
// coder_actions.c
int				debug_and_refactor(t_coder *coder);
int				do_compile(t_coder *coder);
void			release_dongles(t_coder *coder);
// coder.c
void			submit_first_requests(t_sim *sim);
void			*coder_routine(void *arg);
// monitor.c
void			*monitor_routine(void *arg);
// threads.c
int				start_threads(t_sim *sim);
void			join_threads(t_sim *sim);

#endif