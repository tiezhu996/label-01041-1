# 足球联赛积分管理系统 API 文档

## 概述

本系统提供RESTful API接口，用于管理足球联赛的球队、比赛和积分信息。

- **基础URL**: `http://localhost:8081/api`
- **数据格式**: JSON
- **字符编码**: UTF-8

## 响应格式

### 成功响应

```json
{
  "success": true,
  "data": { ... }
}
```

### 错误响应

```json
{
  "error": "错误描述信息"
}
```

### HTTP状态码

| 状态码 | 说明 |
|--------|------|
| 200 | 请求成功 |
| 201 | 创建成功 |
| 400 | 请求参数错误 |
| 404 | 资源不存在 |
| 500 | 服务器内部错误 |

---

## 球队管理 API

### 获取所有球队

获取系统中所有球队的列表。

**请求**

```
GET /api/teams
```

**响应**

```json
{
  "teams": [
    {
      "id": "T001",
      "name": "北京国安",
      "coach": "张三",
      "logoPath": "",
      "players": [
        {
          "name": "李四",
          "number": 10,
          "position": "中场"
        }
      ]
    }
  ],
  "count": 1
}
```

### 获取单个球队

根据ID获取球队详情。

**请求**

```
GET /api/teams/{id}
```

**参数**

| 参数 | 类型 | 说明 |
|------|------|------|
| id | string | 球队ID，如 "T001" |

**响应**

```json
{
  "id": "T001",
  "name": "北京国安",
  "coach": "张三",
  "logoPath": "",
  "players": [
    {
      "name": "李四",
      "number": 10,
      "position": "中场"
    }
  ]
}
```

### 添加球队

创建新球队。

**请求**

```
POST /api/teams
Content-Type: application/json

{
  "name": "新球队名称",
  "coach": "教练姓名"
}
```

**参数**

| 参数 | 类型 | 必填 | 说明 |
|------|------|------|------|
| name | string | 是 | 球队名称 |
| coach | string | 否 | 教练姓名 |

**响应**

```json
{
  "id": "T009",
  "name": "新球队名称",
  "coach": "教练姓名",
  "logoPath": "",
  "players": []
}
```

### 更新球队

更新球队信息。

**请求**

```
PUT /api/teams/{id}
Content-Type: application/json

{
  "name": "更新后的名称",
  "coach": "新教练"
}
```

**响应**

```json
{
  "id": "T001",
  "name": "更新后的名称",
  "coach": "新教练",
  "logoPath": "",
  "players": []
}
```

### 删除球队

删除指定球队。

**请求**

```
DELETE /api/teams/{id}
```

**响应**

```json
{
  "success": true
}
```

---

## 球员管理 API

### 添加球员

为球队添加新球员。

**请求**

```
POST /api/teams/{teamId}/players
Content-Type: application/json

{
  "name": "球员姓名",
  "number": 10,
  "position": "中场"
}
```

**参数**

| 参数 | 类型 | 必填 | 说明 |
|------|------|------|------|
| name | string | 是 | 球员姓名 |
| number | number | 是 | 球衣号码（1-99） |
| position | string | 是 | 位置（门将/后卫/中场/前锋） |

**响应**

```json
{
  "success": true
}
```

### 移除球员

从球队中移除球员。

**请求**

```
DELETE /api/teams/{teamId}/players/{playerName}
```

**参数**

| 参数 | 类型 | 说明 |
|------|------|------|
| teamId | string | 球队ID |
| playerName | string | 球员姓名（需URL编码） |

**响应**

```json
{
  "success": true
}
```

---

## 比赛管理 API

### 获取所有比赛

获取所有比赛列表。

**请求**

```
GET /api/matches
```

**响应**

```json
{
  "matches": [
    {
      "id": "M001",
      "homeTeamId": "T001",
      "awayTeamId": "T002",
      "homeTeamName": "北京国安",
      "awayTeamName": "上海申花",
      "date": "2025-03-01",
      "venue": "工人体育场",
      "homeScore": 2,
      "awayScore": 1,
      "status": "COMPLETED",
      "round": 1
    }
  ],
  "count": 1
}
```

### 获取单场比赛

根据ID获取比赛详情。

**请求**

```
GET /api/matches/{id}
```

**响应**

```json
{
  "id": "M001",
  "homeTeamId": "T001",
  "awayTeamId": "T002",
  "homeTeamName": "北京国安",
  "awayTeamName": "上海申花",
  "date": "2025-03-01",
  "venue": "工人体育场",
  "homeScore": 2,
  "awayScore": 1,
  "status": "COMPLETED",
  "round": 1
}
```

### 添加比赛

创建新比赛。

**请求**

```
POST /api/matches
Content-Type: application/json

{
  "homeTeamId": "T001",
  "awayTeamId": "T002",
  "date": "2025-03-15",
  "venue": "主场",
  "round": 5
}
```

**参数**

| 参数 | 类型 | 必填 | 说明 |
|------|------|------|------|
| homeTeamId | string | 是 | 主队ID |
| awayTeamId | string | 是 | 客队ID |
| date | string | 是 | 比赛日期（YYYY-MM-DD） |
| venue | string | 否 | 比赛场地 |
| round | number | 否 | 轮次 |

**响应**

返回创建的比赛详情。

### 录入比分

录入比赛结果。比赛状态将自动更新为"已结束"。

**请求**

```
POST /api/matches/{id}/result
Content-Type: application/json

{
  "homeScore": 2,
  "awayScore": 1
}
```

**参数**

| 参数 | 类型 | 说明 |
|------|------|------|
| homeScore | number | 主队进球数 |
| awayScore | number | 客队进球数 |

**响应**

返回更新后的比赛详情。

### 删除比赛

删除指定比赛。

**请求**

```
DELETE /api/matches/{id}
```

**响应**

```json
{
  "success": true
}
```

---

## 赛程管理 API

### 生成双循环赛程

自动生成主客场双循环赛程。

**请求**

```
POST /api/schedule/generate
Content-Type: application/json

{
  "startDate": "2025-03-01"
}
```

**参数**

| 参数 | 类型 | 必填 | 说明 |
|------|------|------|------|
| startDate | string | 是 | 赛程开始日期 |

**响应**

```json
{
  "success": true,
  "matchesGenerated": 56
}
```

**说明**

- 使用轮转法生成公平的对阵安排
- 每两轮之间间隔7天
- 双循环意味着每两队互相打两场（主客各一场）

---

## 积分榜 API

### 获取积分榜

获取当前联赛积分榜。

**请求**

```
GET /api/standings
```

**响应**

```json
{
  "standings": [
    {
      "rank": 1,
      "teamId": "T001",
      "teamName": "北京国安",
      "played": 10,
      "won": 7,
      "drawn": 2,
      "lost": 1,
      "goalsFor": 20,
      "goalsAgainst": 8,
      "goalDifference": 12,
      "points": 23,
      "recentForm": ["W", "W", "D", "W", "L"]
    }
  ],
  "totalTeams": 8
}
```

**字段说明**

| 字段 | 说明 |
|------|------|
| rank | 排名（积分和净胜球相同时并列） |
| played | 比赛场次 |
| won | 胜场 |
| drawn | 平场 |
| lost | 负场 |
| goalsFor | 进球数 |
| goalsAgainst | 失球数 |
| goalDifference | 净胜球 |
| points | 积分 |
| recentForm | 最近5场战绩（W=胜, D=平, L=负） |

**积分规则**

- 胜利：+3分
- 平局：+1分
- 失败：+0分

**排名规则**

1. 积分高者排名靠前
2. 积分相同时，净胜球多者靠前
3. 净胜球相同则并列

---

## 统计数据 API

### 获取统计数据

获取联赛统计概要。

**请求**

```
GET /api/stats
```

**响应**

```json
{
  "totalMatches": 28,
  "totalGoals": 75,
  "avgGoals": "2.68",
  "topTeam": "北京国安",
  "topScorer": "上海申花",
  "bestDefense": "广州恒大"
}
```

**字段说明**

| 字段 | 说明 |
|------|------|
| totalMatches | 已完成的比赛总数 |
| totalGoals | 总进球数 |
| avgGoals | 场均进球数 |
| topTeam | 积分榜领头羊 |
| topScorer | 进球最多的球队 |
| bestDefense | 失球最少的球队 |

---

## 比赛状态说明

| 状态值 | 显示文本 | 说明 |
|--------|----------|------|
| SCHEDULED | 未开始 | 比赛日期在未来 |
| - | 进行中 | 比赛日期为当天（前端自动判断） |
| - | 待录入 | 比赛日期已过但未录入比分（前端自动判断） |
| COMPLETED | 已结束 | 比赛已录入比分 |

---

## 错误码说明

| 错误信息 | 说明 | 解决方案 |
|----------|------|----------|
| Team not found | 球队不存在 | 检查球队ID是否正确 |
| Match not found | 比赛不存在 | 检查比赛ID是否正确 |
| Team name is required | 缺少球队名称 | 添加name字段 |
| Invalid path | 无效的请求路径 | 检查API路径格式 |

---

## 使用示例

### cURL 示例

```bash
# 获取所有球队
curl http://localhost:8081/api/teams

# 添加球队
curl -X POST http://localhost:8081/api/teams \
  -H "Content-Type: application/json" \
  -d '{"name": "新球队", "coach": "教练"}'

# 添加球员
curl -X POST http://localhost:8081/api/teams/T001/players \
  -H "Content-Type: application/json" \
  -d '{"name": "张三", "number": 10, "position": "中场"}'

# 录入比分
curl -X POST http://localhost:8081/api/matches/M001/result \
  -H "Content-Type: application/json" \
  -d '{"homeScore": 2, "awayScore": 1}'

# 获取积分榜
curl http://localhost:8081/api/standings
```

### JavaScript 示例

```javascript
// 获取积分榜
const response = await fetch('/api/standings');
const data = await response.json();
console.log(data.standings);

// 添加比赛
const match = await fetch('/api/matches', {
  method: 'POST',
  headers: { 'Content-Type': 'application/json' },
  body: JSON.stringify({
    homeTeamId: 'T001',
    awayTeamId: 'T002',
    date: '2025-03-15'
  })
});
```

---

## 版本历史

| 版本 | 日期 | 说明 |
|------|------|------|
| v1.3.0 | 2026-02 | 增强可视化、添加球员管理API |
| v1.2.0 | 2026-02 | 添加球员管理功能 |
| v1.1.0 | 2026-02 | 中文界面、自定义组件 |
| v1.0.0 | 2026-02 | 初始版本 |
