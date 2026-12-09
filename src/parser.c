/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   parser.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: manferre <manferre@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/04 15:20:06 by manferre          #+#    #+#             */
/*   Updated: 2026/12/09 19:42:13 by manferre         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	is_int(char	*str)
{
	int		start;
	int		len;
	int		i;
	char	*limit;

	start = 0;
	limit = "2147483647";
	if (str[0] == '-')
	{
		start = 1;
		limit = "2147483648";
	}
	len = strlen(str + start);
	if (len == 0 || len > 10 || (str[start] == '0' && len > 1))
		return (0);
	i = start;
	while (str[i])
	{
		if (str[i] < '0' || str[i] > '9')
			return (0);
		i++;
	}
	if (len == 10 && strcmp(str + start, limit) > 0)
		return (0);
	return (1);
}

static int	parse_coders(char **argv, t_parameters *params)
{
	int		nbr;
	char	*msg_1;
	char	*msg_2;

	msg_1 = "Error: number_of_coders must be a positive integer.\n";
	msg_2 = "Error: number_of_coders exceeds internal limit of 200.\n";
	if (!(is_int(argv[1])))
		return (fprintf(stderr, "%s", msg_1), 1);
	nbr = atoi(argv[1]);
	if (nbr <= 0)
		return (fprintf(stderr, "%s", msg_1), 2);
	if (nbr > 200)
		return (fprintf(stderr, "%s", msg_2), 3);
	params->nbr_coders = nbr;
	return (0);
}

static int	parse_times(char **argv, t_parameters *params)
{
	char	*msg_1;
	char	*msg_2;
	char	*msg_3;
	char	*msg_4;

	msg_1 = "Error: time_to_burnout must be a positive integer.\n";
	msg_2 = "Error: time_to_compile must be a positive integer.\n";
	msg_3 = "Error: time_to_debug must be a positive integer.\n";
	msg_4 = "Error: time_to_refactor must be a positive integer.\n";
	if (!(is_int(argv[2])) || atoi(argv[2]) <= 0)
		return (fprintf(stderr, "%s", msg_1), 1);
	params->time_to_burnout = atoi(argv[2]);
	if (!(is_int(argv[3])) || atoi(argv[3]) <= 0)
		return (fprintf(stderr, "%s", msg_2), 2);
	params->time_to_compile = atoi(argv[3]);
	if (!(is_int(argv[4])) || atoi(argv[4]) <= 0)
		return (fprintf(stderr, "%s", msg_3), 3);
	params->time_to_debug = atoi(argv[4]);
	if (!(is_int(argv[5])) || atoi(argv[5]) <= 0)
		return (fprintf(stderr, "%s", msg_4), 4);
	params->time_to_refactor = atoi(argv[5]);
	return (0);
}

static int	parse_final_args(char **argv, t_parameters *params)
{
	char	*msg_1;
	char	*msg_2;
	char	*msg_3;

	msg_1 = "Error: number_of_compiles_required must be a positive integer.\n";
	msg_2 = "Error: dongle_cooldown must be a positive integer or 0.\n";
	msg_3 = "Error: scheduler must be 'fifo' or 'edf'.\n";
	if (!(is_int(argv[6])) || atoi(argv[6]) <= 0)
		return (fprintf(stderr, "%s", msg_1), 1);
	params->compiles_required = atoi(argv[6]);
	if (!(is_int(argv[7])) || atoi(argv[7]) < 0)
		return (fprintf(stderr, "%s", msg_2), 2);
	params->dongle_cooldown = atoi(argv[7]);
	if (strcmp(argv[8], "fifo") && strcmp(argv[8], "edf"))
		return (fprintf(stderr, "%s", msg_3), 3);
	if (!(strcmp(argv[8], "fifo")))
		params->scheduler = FIFO;
	else
		params->scheduler = EDF;
	return (0);
}

int	parse(int argc, char **argv, t_parameters *params)
{
	if (argc != 9)
		return (ft_usage_error("Incorrect nbr of arguments provided."), 1);
	if (parse_coders(argv, params))
		return (2);
	if (parse_times(argv, params))
		return (3);
	if (parse_final_args(argv, params))
		return (4);
	return (0);
}
