//
//  latlng_util.h
//  geo
//
//  Created by zhangbaojin on 2023/12/26.
//

#ifndef _LATLNGUTIL_H_
#define _LATLNGUTIL_H_
#include "v_point.h"

namespace baidu::rtos_map::utils::geo
{
    
    /**
     * @class LatLngUtil
     * @brief 坐标转换工具类
     */
    class LatLngUtil
    {
    public:
        /**
         * @brief 将 WGS84 坐标转换为 GCJ02 坐标
         *
         * 将给定的 WGS84 坐标转换为 GCJ02 坐标，并返回转换后的 GCJ02 坐标。
         *
         * @param wgs84pt WGS84 坐标
         *
         * @return 转换后的 GCJ02 坐标
         */
        static VDPOINT WGS84ToGCJ02(const VDPOINT &wgs84pt);
        /**
         * @brief 将 WGS84 坐标转换为 GCJ02 坐标
         *
         * 将给定的 WGS84 坐标转换为 GCJ02 坐标，并返回转换后的 GCJ02 坐标。
         *
         * @param lon WGS84 经度坐标
         * @param lat WGS84 纬度坐标
         *
         * @return GCJ02 坐标点
         */
        static VDPOINT WGS84ToGCJ02(double lon, double lat);

        /**
         * @brief 将 GCJ02 坐标转换为 BD09 坐标
         *
         * 将给定的 GCJ02 坐标转换为 BD09 坐标，并返回转换后的 BD09 坐标。
         *
         * @param gcj02pt GCJ02 坐标点
         *
         * @return 转换后的 BD09 坐标点
         */
        static VDPOINT GCJ02ToBD09(const VDPOINT &gcj02pt);
        /**
         * @brief 将 GCJ02 坐标转换为 BD09 坐标
         *
         * 将给定的 GCJ02 坐标转换为 BD09 坐标，并返回转换后的 BD09 坐标。
         *
         * @param lon GCJ02 坐标的经度
         * @param lat GCJ02 坐标的纬度
         *
         * @return 转换后的 BD09 坐标
         */
        static VDPOINT GCJ02ToBD09(double lon, double lat);

        /**
         * @brief 将 WGS84 坐标转换为 BD09 坐标
         *
         * 将给定的 WGS84 坐标转换为 BD09 坐标，并返回转换后的 BD09 坐标。
         *
         * @param wgs84pt WGS84 坐标点
         *
         * @return 转换后的 BD09 坐标点
         */
        static VDPOINT WGS84ToBD09(const VDPOINT &wgs84pt);
        /**
         * @brief 将WGS84坐标转换为BD09坐标
         *
         * 将给定的 WGS84 坐标转换为 BD09 坐标，并返回转换后的 BD09 坐标。
         *
         * @param lon WGS84经度坐标
         * @param lat WGS84纬度坐标
         *
         * @return 转换后的BD09坐标点
         */
        static VDPOINT WGS84ToBD09(double lon, double lat);

        /**
         * @brief 将 BD09 坐标转换为 GCJ02 坐标
         *
         * 将给定的 BD09 坐标转换为 GCJ02 坐标，并返回转换后的 GCJ02 坐标。
         *
         * @param bd09pt BD09 坐标点
         *
         * @return 转换后的 GCJ02 坐标点
         */
        static VDPOINT BD09ToGCJ02(const VDPOINT &bd09pt);
        /**
         * @brief 将 BD09 坐标转换为 GCJ02 坐标
         *
         * 将给定的 BD09 坐标转换为 GCJ02 坐标，并返回转换后的 GCJ02 坐标。
         *
         * @param bd_lon BD09 经度
         * @param bd_lat BD09 纬度
         *
         * @return 转换后的 GCJ02 坐标
         */
        static VDPOINT BD09ToGCJ02(double bd_lon, double bd_lat);

        /**
         * @brief 将百度经纬度转换为百度墨卡托坐标
         *
         * 将给定的百度经纬度坐标转换为百度墨卡托坐标。
         *
         * @param pt 百度经纬度坐标
         *
         * @return 返回转换后的百度墨卡托坐标
         */
        static VDPOINT BD09ToBDMercator(const VDPOINT &pt);
        /**
         * @brief 将百度经纬度转换为百度墨卡托坐标
         *
         * 将给定的百度经纬度坐标转换为百度墨卡托坐标。
         *
         * @param bd_lon BD09 坐标系的经度
         * @param bd_lat BD09 坐标系的纬度
         *
         * @return 转换后的 BDMercator 坐标系中的坐标点
         */
        static VDPOINT BD09ToBDMercator(double bd_lon, double bd_lat);

        /**
         * @brief 将百度墨卡托坐标转换为百度经纬度
         *
         * 将给定的百度墨卡托坐标转换为百度经纬度坐标。
         *
         * @param pt 百度墨卡托坐标
         *
         * @return 转换后的百度经纬度坐标
         */
        static VDPOINT BDMercatorToBD09(const VDPOINT &pt);
        /**
         * @brief 将百度墨卡托坐标转换为百度经纬度
         *
         * 将给定的百度墨卡托坐标转换为百度经纬度坐标。
         *
         * @param mc_x 墨卡托投影横坐标
         * @param mc_y 墨卡托投影纵坐标
         *
         * @return 转换后的百度经纬度坐标
         */
        static VDPOINT BDMercatorToBD09(double mc_x, double mc_y);

        /**
         * @brief 计算两个经纬度之间的距离
         *
         * 根据给定的两个经纬度坐标，计算它们之间的距离。
         *
         * @param llpt0 第一个经纬度坐标
         * @param llpt1 第二个经纬度坐标
         *
         * @return 两个经纬度之间的距离
         */
        static double CalculateDistance(const VDPOINT &llpt0, const VDPOINT &llpt1);

        /**
         * @param GCJ02_lon GCJ02 坐标系的经度
         * @param GCJ02_lat GCJ02 坐标系的纬度
         * @return 转换后的百度墨卡托坐标
         */
        static VDPOINT GCJ02ToBDMercator(double GCJ02_lon, double GCJ02_lat);
    };
}
#endif /* _LATLNGUTIL_H_ */
