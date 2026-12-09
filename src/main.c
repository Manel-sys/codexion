/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: manferre <manferre@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/04 18:39:14 by manferre          #+#    #+#             */
/*   Updated: 2026/12/09 16:05:59 by manferre         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

int	main(int argc, char **argv)
{
	t_parameters	params;
	t_sim			sim;

	memset(&sim, 0, sizeof(t_sim));
	if (parse(argc, argv, &params))
		return (1);
	if (init_sim(&sim, &params))
	{
		fprintf(stderr, "Error: failed to initialize the simulation.\n");
		return (1);
	}
	if (start_threads(&sim))
	{
		fprintf(stderr, "Error: failed to create a thread.\n");
		clean_up(&sim);
		return (1);
	}
	begin_sim(&sim);
	join_threads(&sim);
	clean_up(&sim);
	return (0);
}
