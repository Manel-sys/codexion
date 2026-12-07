/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   cleanup.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: manferre <manferre@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/07 13:11:32 by manferre          #+#    #+#             */
/*   Updated: 2026/12/07 16:32:02 by manferre         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

void	free_dongles(t_sim *sim, int nb_heaps, int nb_mutexes)
{
	int	i;

	i = 0;
	while (i < nb_heaps)
	{
		heap_free(&sim->dongles[i].heap);
		i++;
	}
	i = 0;
	while (i < nb_mutexes)
	{
		pthread_mutex_destroy(&sim->dongles[i].mutex);
		i++;
	}
	free(sim->dongles);
	sim->dongles = NULL;
}

void	free_coders(t_sim *sim, int nb_mutexes, int nb_conds)
{
	int	i;

	i = 0;
	while (i < nb_mutexes)
	{
		pthread_mutex_destroy(&sim->coders[i].mutex);
		i++;
	}
	i = 0;
	while (i < nb_conds)
	{
		pthread_cond_destroy(&sim->coders[i].cond);
		i++;
	}
	free(sim->coders);
	sim->coders = NULL;
}

void	destroy_mutexes(t_sim *sim, int err)
{
	if (err > 1)
		pthread_mutex_destroy(&sim->start_mutex);
	if (err > 2)
		pthread_mutex_destroy(&sim->stop_mutex);
	if (err > 3)
		pthread_mutex_destroy(&sim->tickets_mutex);
	if (err > 4)
		pthread_mutex_destroy(&sim->log_mutex);
}

void	clean_shared_resources(t_sim *sim)
{
	pthread_mutex_destroy(&sim->start_mutex);
	pthread_mutex_destroy(&sim->stop_mutex);
	pthread_mutex_destroy(&sim->tickets_mutex);
	pthread_mutex_destroy(&sim->log_mutex);
	pthread_cond_destroy(&sim->start_cond);
}

void	clean_up(t_sim *sim)
{
	int	n;

	n = sim->params.nbr_coders;
	if (sim->dongles != NULL)
		free_dongles(sim, n, n);
	if (sim->coders != NULL)
		free_coders(sim, n, n);
	clean_shared_resources(sim);
}
