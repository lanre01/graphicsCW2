

std::vector<point> GenerateDesertControlPoints(int num_curves, int points_per_curve, float width, float max_height) {
    std::vector<point> all_controls;
    std::srand(static_cast<unsigned>(time(0))); // Seed for random heights

    for (int curve = 0; curve < num_curves; ++curve) {
        std::vector<point> controls;
        float z_pos = -width / 2 + (width / (num_curves - 1)) * curve;

        // Generate control points for this curve
        for (int i = 0; i < points_per_curve; ++i) {
            float x_pos = -width / 2 + (width / (points_per_curve - 1)) * i;
            // Random height with some smoothing
            float height = max_height * ((float)std::rand() / RAND_MAX) * 0.7f;
            if (i > 0 && i < points_per_curve - 1) {
                // Smooth with neighbors
                height = (controls[i - 1].y + height) * 0.5f;
            }
            controls.emplace_back(x_pos, height, z_pos);
        }

        // Add to master list
        all_controls.insert(all_controls.end(), controls.begin(), controls.end());
    }

    return all_controls;
}

void CreateDesertSurface(int& vertex_count, float* vertex_data) {
    // Generate control points
    const int num_curves = 10;
    const int points_per_curve = 8;
    const float terrain_width = 20.0f;
    const float max_height = 3.0f;

    auto control_points = GenerateDesertControlPoints(num_curves, points_per_curve, terrain_width, max_height);

    // Evaluate curves
    const int evaluations_per_curve = 30;
    std::vector<std::vector<point>> all_curves;

    for (int i = 0; i < num_curves; ++i) {
        std::vector<point> curve_points;
        std::vector<point> current_controls(
            control_points.begin() + i * points_per_curve,
            control_points.begin() + (i + 1) * points_per_curve
        );

        auto curve = EvaluateBezierCurve(current_controls, evaluations_per_curve);
        all_curves.push_back(curve);
    }

    // Create triangles between curves
    std::vector<point> vertices;
    for (int curve_idx = 0; curve_idx < num_curves - 1; ++curve_idx) {
        const auto& curve1 = all_curves[curve_idx];
        const auto& curve2 = all_curves[curve_idx + 1];

        for (int pt_idx = 0; pt_idx < evaluations_per_curve - 1; ++pt_idx) {
            // Create two triangles for each quad
            point p1 = curve1[pt_idx];
            point p2 = curve1[pt_idx + 1];
            point p3 = curve2[pt_idx];
            point p4 = curve2[pt_idx + 1];

            // First triangle
            vertices.push_back(p1);
            vertices.push_back(p2);
            vertices.push_back(p3);

            // Second triangle
            vertices.push_back(p2);
            vertices.push_back(p4);
            vertices.push_back(p3);
        }
    }

    // Convert to float array with color (sand color)
    int num_verts, num_floats;
    vertex_data = MakeFloatsFromVector(vertices, num_verts, num_floats,
        0.76f, 0.70f, 0.50f); // Sand color

    vertex_count = num_verts;

    std::cout << num_verts << ", " << num_floats << ", " << vertex_data[1] << std::endl;

    
}