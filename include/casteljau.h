#include <list>
#include <vector>
#include <algorithm>

#include "point.h"

point evaluate(float t, std::list<point> P)
{
	std::list<point> Q = P;

	while (Q.size() > 1)
	{
		std::list<point> R;
		point p1 = Q.front();
		Q.pop_front();

		while (Q.size() > 0)
		{
			point p2 = Q.front();
			point p = (((1 - t) * p1) + (t * p2));
			R.push_back(p);
			p1 = Q.front();
			Q.pop_front();
		}
		
		Q.clear();
		Q = R;
		
	}
	return Q.front();
}

std::vector<point> EvaluateBezierCurve(std::vector<point>ctrl_points, int num_evaluations)
{
	std::list<point> ps(ctrl_points.begin(), ctrl_points.end());
	std::vector<point> curve;

	float offset = 1.0 / num_evaluations;

	curve.push_back(ctrl_points[0]);

	for (int e = 0; e < num_evaluations; e++)
	{
		point p = evaluate(offset * (e + 1), ps);
		curve.push_back(p);
	}



	return curve;
}

float* MakeFloatsFromVector(std::vector<point> curve, int& num_verts, int& num_floats, float r, float g, float b)
{
	num_verts = curve.size();
	if (num_verts == 0)
		return nullptr;

	num_floats = num_verts * 6;
	float* vertices = new float[num_floats];

	for (int i = 0; i < num_verts; ++i)
	{
		vertices[i * 6 + 0] = curve[i].x;
		vertices[i * 6 + 1] = curve[i].y;
		vertices[i * 6 + 2] = curve[i].z;
		vertices[i * 6 + 3] = r;
		vertices[i * 6 + 4] = g;
		vertices[i * 6 + 5] = b;
	}

	return vertices;
}
