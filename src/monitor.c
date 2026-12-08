/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   monitor.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: manferre <manferre@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/08 20:09:31 by manferre          #+#    #+#             */
/*   Updated: 2026/12/08 20:37:19 by manferre         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	check_burnout(t_sim *sim)
{
	long	now;
	long	last_compile;
	int		i;

	i = 0;
	now = get_curr_time();
	while (i < sim->params.nbr_coders)
	{
		pthread_mutex_lock(&sim->coders[i].mutex);
		last_compile = sim->coders[i].last_compile;
		pthread_mutex_unlock(&sim->coders[i].mutex);
		if (now - last_compile >= sim->params.time_to_burnout)
		{
			log_burnout(sim, &sim->coders[i]);
			return (1);
		}
		i++;
	}
	return (0);
}

static int	all_done(t_sim *sim)
{
	int	i;
	int	cnt_compiles;

	i = 0;
	while (i < sim->params.nbr_coders)
	{
		pthread_mutex_lock(&sim->coders[i].mutex);
		cnt_compiles = sim->coders[i].cnt_compiles;
		pthread_mutex_unlock(&sim->coders[i].mutex);
		if (cnt_compiles < sim->params.compiles_required)
			return (0);
		i++;
	}
	return (1);
}

static void	wake_all(t_sim *sim)
{
	int	i;

	i = 0;
	while (i < sim->params.nbr_coders)
	{
		notify_coder(&sim->coders[i]);
		i++;
	}
}

void	*monitor_routine(void *arg)
{
	t_sim	*sim;

	sim = (t_sim *)arg;
	wait_for_start(sim);
	if (is_sim_stopped(sim))
		return (NULL);
	while (1)
	{
		if (check_burnout(sim))
		{
			wake_all(sim);
			break ;
		}
		if (all_done(sim))
		{
			set_stop(sim);
			wake_all(sim);
			break ;
		}
		usleep(500);
	}
	return (NULL);
}
