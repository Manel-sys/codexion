/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   codexion.h                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: manferre <manferre@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/03 17:57:38 by manferre          #+#    #+#             */
/*   Updated: 2026/12/03 20:16:44 by manferre         ###   ########.fr       */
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
	int				star_flag;
	pthread_mutex_t	stop_mutex;
	int				stop_flag;
	pthread_mutex_t	tickets_mutex;
	unsigned long	cnt_next_ticket;
	pthread_mutex_t	log_mutex;
}	t_sim;

#endif