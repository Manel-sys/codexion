/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: manferre <manferre@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/04 18:39:14 by manferre          #+#    #+#             */
/*   Updated: 2026/12/08 19:45:44 by manferre         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

int	main(int argc, char **argv)
{
	t_parameters	params;
	t_sim			sim;
	int				i;

	memset(&sim, 0, sizeof(t_sim));
	i = 0;
	if (parse(argc, argv, &params))
		return (1);
	if (init_sim(&sim, &params))
		return (1);
	while (i < params.nbr_coders)
	{
		pthread_create(&sim.coders[i].thread, NULL, coder_routine, &sim.coders[i]);
		i++;
	}
	begin_sim(&sim);
	usleep(3000000);
	set_stop(&sim);
	i = 0;
	while (i < params.nbr_coders)
	{
		notify_coder(&sim.coders[i]);
		i++;
	}
	i = 0;
	while (i < params.nbr_coders)
	{
		pthread_join(sim.coders[i].thread, NULL);
		i++;
	}
	clean_up(&sim);
	return (0);
}
