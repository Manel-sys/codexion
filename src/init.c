/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   init.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: manferre <manferre@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/07 12:20:15 by manferre          #+#    #+#             */
/*   Updated: 2026/12/09 19:59:40 by manferre         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	init_dongles(t_sim *sim, t_parameters *params)
{
	int	i;

	i = 0;
	while (i < params->nbr_coders)
	{
		sim->dongles[i].held = 0;
		sim->dongles[i].cooldown_end = 0;
		if (pthread_mutex_init(&sim->dongles[i].mutex, NULL))
			return (free_dongles(sim, i, i), 1);
		if (heap_init(&sim->dongles[i].heap, 2, params->scheduler))
			return (free_dongles(sim, i, i + 1), 1);
		i++;
	}
	return (0);
}

static void	init_coders_dongles(t_sim *sim, int index, int nbr_coders)
{
	if (index < nbr_coders - 1)
	{
		sim->coders[index].low = &sim->dongles[index];
		sim->coders[index].high = &sim->dongles[index + 1];
	}
	else
	{
		sim->coders[index].low = &sim->dongles[0];
		sim->coders[index].high = &sim->dongles[index];
	}
}

static int	init_coders(t_sim *sim, t_parameters *params)
{
	int	i;

	i = 0;
	while (i < params->nbr_coders)
	{
		sim->coders[i].id = i + 1;
		init_coders_dongles(sim, i, params->nbr_coders);
		sim->coders[i].sim = sim;
		sim->coders[i].cnt_compiles = 0;
		sim->coders[i].last_compile = 0;
		sim->coders[i].should_recheck = 0;
		if (pthread_mutex_init(&sim->coders[i].mutex, NULL))
			return (free_coders(sim, i, i), 1);
		if (pthread_cond_init(&sim->coders[i].cond, NULL))
			return (free_coders(sim, i + 1, i), 1);
		i++;
	}
	return (0);
}

static int	init_shared_resources(t_sim *sim, t_parameters *params)
{
	int	n;

	n = params->nbr_coders;
	if (pthread_mutex_init(&sim->start_mutex, NULL))
		return (free_dongles(sim, n, n), free_coders(sim, n, n), 1);
	if (pthread_mutex_init(&sim->stop_mutex, NULL))
		return (free_dongles(sim, n, n), free_coders(sim, n, n), 2);
	if (pthread_mutex_init(&sim->tickets_mutex, NULL))
		return (free_dongles(sim, n, n), free_coders(sim, n, n), 3);
	if (pthread_mutex_init(&sim->log_mutex, NULL))
		return (free_dongles(sim, n, n), free_coders(sim, n, n), 4);
	if (pthread_cond_init(&sim->start_cond, NULL))
		return (free_dongles(sim, n, n), free_coders(sim, n, n), 5);
	return (0);
}

int	init_sim(t_sim *sim, t_parameters *params)
{
	int	n;
	int	err;

	n = params->nbr_coders;
	sim->params = *params;
	sim->coders = malloc(sizeof(t_coder) * n);
	if (sim->coders == NULL)
		return (1);
	sim->dongles = malloc(sizeof(t_dongle) * n);
	if (sim->dongles == NULL)
		return (free_coders(sim, 0, 0), 1);
	if (init_dongles(sim, params))
		return (free_coders(sim, 0, 0), 1);
	if (init_coders(sim, params))
		return (free_dongles(sim, n, n), 1);
	err = init_shared_resources(sim, params);
	if (err)
		return (destroy_mutexes(sim, err), 1);
	sim->cnt_next_ticket = n;
	sim->start_flag = 0;
	sim->stop_flag = 0;
	return (0);
}
