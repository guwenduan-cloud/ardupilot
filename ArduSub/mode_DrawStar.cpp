#include "Sub.h"

/*
 * DrawStar Flight Mode - Draws a perfect five-point star
 */

bool ModeDrawStar::init(bool ignore_checks)
{
    if (!ModeGuided::init(ignore_checks)) {
        gcs().send_text(MAV_SEVERITY_ERROR, "DrawStar: Parent init failed");
        return false;
    }

    gcs().send_text(MAV_SEVERITY_INFO, "🎯 DrawStar: Starting FIVE-POINT STAR");
    
    // 获取当前位置作为中心
    center_point = inertial_nav.get_position_neu_cm();
    gcs().send_text(MAV_SEVERITY_INFO, "📍 Center: (%.1f, %.1f)m", 
                   center_point.x * 0.01f, center_point.y * 0.01f);
    
    // 设置五角星参数
    outer_radius_cm = 1000.0f;    // 外半径 10米
    inner_radius_cm = 382.0f;     // 内半径 3.82米（黄金分割比例）
    point_index = 0;
    last_action_ms = AP_HAL::millis();
    star_completed = false;
    start_time_ms = AP_HAL::millis();
    
    // 生成五角星的所有顶点（10个点）
    generate_star_points();
    
    // 设置第一个目标点
    if (!set_next_target()) {
        gcs().send_text(MAV_SEVERITY_ERROR, "❌ DrawStar: Failed to set first target");
        return false;
    }
    
    gcs().send_text(MAV_SEVERITY_INFO, "✅ DrawStar: Will draw perfect 5-point star");
    gcs().send_text(MAV_SEVERITY_INFO, "   Outer radius: %.1fm, Inner radius: %.1fm", 
                   outer_radius_cm * 0.01f, inner_radius_cm * 0.01f);
    return true;
}

void ModeDrawStar::generate_star_points()
{
    // 五角星有10个顶点：5个外顶点 + 5个内顶点
    // 角度：从正东开始，每隔36度一个点
    
    for (int i = 0; i < 10; i++) {
        float angle_deg = i * 36.0f;      // 每个点相隔36度
        float angle_rad = radians(angle_deg);
        
        // 偶数索引是外顶点，奇数索引是内顶点
        float radius = (i % 2 == 0) ? outer_radius_cm : inner_radius_cm;
        
        star_points[i] = center_point + Vector3f(
            cosf(angle_rad) * radius,
            sinf(angle_rad) * radius,
            0
        );
    }
    
    // 正确的五角星绘制顺序（10个点形成一个星形）：
    // 从外顶点0开始，按顺序连接所有点
    // 顺序：0→2→4→6→8→1→3→5→7→9→0
    for (int i = 0; i <= 10; i++) {
        draw_order[i] = (i * 2) % 10;  // 0,2,4,6,8,1,3,5,7,9,0
    }
    total_points = 11;  // 10个线段 + 回到起点
}

bool ModeDrawStar::set_next_target()
{
    if (star_completed) {
        gcs().send_text(MAV_SEVERITY_INFO, "⭐ DrawStar: Star completed! Holding position.");
        return false;
    }
    
    // 获取当前要绘制的顶点索引
    uint8_t vertex_index = draw_order[point_index];
    Vector3f target = star_points[vertex_index];
    
    // 计算是第几个点
    uint8_t display_num = point_index + 1;
    
    float dx = (target.x - center_point.x) * 0.01f;
    float dy = (target.y - center_point.y) * 0.01f;
    
    // 判断是外顶点还是内顶点
    const char* vertex_type = (vertex_index % 2 == 0) ? "Outer" : "Inner";
    
    // 更精确的方向描述
    char detailed_dir[32];
    if (fabsf(dx) < 0.1f && fabsf(dy) < 0.1f) {
        snprintf(detailed_dir, sizeof(detailed_dir), "Center");
    } else {
        float angle = atan2f(dy, dx) * 180.0f / M_PI;
        if (angle < 0) angle += 360.0f;
        
        if (angle >= 337.5 || angle < 22.5) snprintf(detailed_dir, sizeof(detailed_dir), "East");
        else if (angle >= 22.5 && angle < 67.5) snprintf(detailed_dir, sizeof(detailed_dir), "Northeast");
        else if (angle >= 67.5 && angle < 112.5) snprintf(detailed_dir, sizeof(detailed_dir), "North");
        else if (angle >= 112.5 && angle < 157.5) snprintf(detailed_dir, sizeof(detailed_dir), "Northwest");
        else if (angle >= 157.5 && angle < 202.5) snprintf(detailed_dir, sizeof(detailed_dir), "West");
        else if (angle >= 202.5 && angle < 247.5) snprintf(detailed_dir, sizeof(detailed_dir), "Southwest");
        else if (angle >= 247.5 && angle < 292.5) snprintf(detailed_dir, sizeof(detailed_dir), "South");
        else snprintf(detailed_dir, sizeof(detailed_dir), "Southeast");
    }
    
    // 调试信息
    gcs().send_text(MAV_SEVERITY_INFO, "➡️ DrawStar [%d/%d]: %s vertex %d", 
                   display_num, total_points, vertex_type, vertex_index + 1);
    gcs().send_text(MAV_SEVERITY_INFO, "   Direction: %s (%.0f°) at (%.1f, %.1f)m", 
                   detailed_dir, atan2f(dy, dx) * 180.0f / M_PI, dx, dy);
    
    // 设置目标
    bool success = guided_set_destination(target);
    
    if (success) {
        point_index++;
        
        // 检查是否完成
        if (point_index >= total_points) {
            star_completed = true;
            gcs().send_text(MAV_SEVERITY_INFO, "🎉✨🌟 DrawStar: PERFECT 5-POINT STAR COMPLETED! 🌟✨🎉");
            gcs().send_text(MAV_SEVERITY_INFO, "   Total distance: %.1fm", 
                           calculate_total_distance() * 0.01f);
        }
        
        last_action_ms = AP_HAL::millis();
    } else {
        gcs().send_text(MAV_SEVERITY_ERROR, "❌ DrawStar: Failed to set target");
    }
    
    return success;
}

float ModeDrawStar::calculate_total_distance()
{
    float total_dist = 0.0f;
    for (int i = 0; i < total_points - 1; i++) {
        uint8_t idx1 = draw_order[i];
        uint8_t idx2 = draw_order[i + 1];
        total_dist += (star_points[idx1] - star_points[idx2]).xy().length();
    }
    return total_dist;
}

void ModeDrawStar::run()
{
    uint32_t now = AP_HAL::millis();
    
    // 每5秒发送一次状态信息
    static uint32_t last_status_ms = 0;
    if (now - last_status_ms > 5000) {
        last_status_ms = now;
        
        Vector3f current_pos = inertial_nav.get_position_neu_cm();
        float dist_to_center = (current_pos - center_point).xy().length() * 0.01f;
        
        if (!star_completed) {
            float progress = (float)point_index / total_points * 100.0f;
            gcs().send_text(MAV_SEVERITY_INFO, "📊 DrawStar: Progress %.0f%%, %.1fm from center", 
                           progress, dist_to_center);
            
            // 显示剩余时间估计
            if (point_index > 0) {
                uint32_t elapsed_ms = now - start_time_ms;
                float avg_time_per_point = (float)elapsed_ms / point_index;
                uint32_t remaining_ms = (uint32_t)(avg_time_per_point * (total_points - point_index));
                gcs().send_text(MAV_SEVERITY_INFO, "   Est. remaining: %ld seconds", remaining_ms / 1000);
            }
        } else {
            gcs().send_text(MAV_SEVERITY_INFO, "✨ DrawStar: Star complete at (%.1f, %.1f)m", 
                           current_pos.x * 0.01f, current_pos.y * 0.01f);
        }
    }
    
    // 检查是否到达当前目标点
    if (!star_completed) {
        // 简化：每点等待时间根据距离调整
        uint32_t wait_time_ms = 10000;  // 默认10秒
        
        // 如果是长距离移动（外顶点之间），多等一会儿
        if (point_index > 0 && point_index < total_points) {
            uint8_t prev_index = draw_order[point_index - 1];
            uint8_t curr_index = draw_order[point_index];
            
            Vector3f prev_point = star_points[prev_index];
            Vector3f curr_point = star_points[curr_index];
            float distance = (prev_point - curr_point).xy().length() * 0.01f;  // 米
            
            // 根据距离调整等待时间（假设速度0.5米/秒）
            wait_time_ms = (uint32_t)(distance / 0.5f * 1000.0f) + 2000;  // 距离/速度 + 2秒缓冲
            
            // 限制最小和最大等待时间
            if (wait_time_ms < 8000) wait_time_ms = 8000;
            if (wait_time_ms > 20000) wait_time_ms = 20000;
        }
        
        if (now - last_action_ms > wait_time_ms) {
            gcs().send_text(MAV_SEVERITY_INFO, "⏰ DrawStar: Moving to point %d/%d", 
                           point_index + 1, total_points);
            set_next_target();
        }
    }
    
    // 调用父类运行函数
    ModeGuided::run();
}