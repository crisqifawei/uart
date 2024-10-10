
print("\nSerialParser: Actions BT Controller Debug")

-- 字符串表
ABCD_FileStrTable   = {}
ABCD_ModuleStrTable = {}
ABCD_ModuleIdTable  = {}
ABCD_SubStrTable    = {}

function ABCD_LoadStrTable(file_name)
    --
    local  f = io.open(file_name, "rb")
    local  num = 0
    
    if (f ~= nil)
    then
        local  curr_module = ""
        local  s_line
        
        for s_line in f:lines()
        do
            local  s1, s2
            
            s1, s2 = string.match(s_line, "#define%s+BT_PRINT_FILENAME_(%g+)%s+([0x%x]+)")
            
            if (s1 ~= nil)
            then
                local  id = tonumber(s2)
                ABCD_FileStrTable[id] = s1
                num = num + 1
            end
            
            s1, s2 = string.match(s_line, "#define%s+BT_PRINT_ID_(%g+)%s+%(([0x%x]+)")
            
            if (s1 ~= nil)
            then
                local  id = tonumber(s2)
                ABCD_ModuleStrTable[id] = s1
                ABCD_ModuleIdTable[s1] = id
                ABCD_SubStrTable[id] = {}
                num = num + 1
            end
            
            s1 = string.match(s_line, "[^|]+|%s*BT_PRINT_ID_([^%s|]+)%s*|")
            
            if (s1 ~= nil)
            then
                curr_module = s1
            end
            
            s1, s2 = string.match(s_line, "#define%s+BT_PRINT_(%g+)%s+BT_PRINT_[^%(]+%(([0x%x]+)")
            
            if (s1 ~= nil)
            then
                local  id = tonumber(s2)
                local  module_id = ABCD_ModuleIdTable[curr_module]
                ABCD_SubStrTable[module_id][id] = s1
                num = num + 1
            end
        end
        
        f:close()
    end
    
    print(file_name..": "..num)
end

-- 加载字符串表
ABCD_LoadStrTable("ctrl_dbg.h")

function ABCD_FormatModuleString(module_id)
    --
    local  s = ABCD_ModuleStrTable[module_id]
    
    if (s == nil)
    then
        s = string.format("MOD_%X", module_id)
    end
    
    return s
end

function ABCD_FormatSubStringAndValue(module_id, sub_id, value)
    --
    local  s = nil
    local  t = ABCD_SubStrTable[module_id]
    
    if (t ~= nil)
    then
        s = t[sub_id]
    end
    
    if (s == nil)
    then
        s = string.format("STR_%X", sub_id)
    end
    
    if (module_id == 0) and (sub_id == 0)
    then
        local  file_id = tonumber(value, 16)
        
        if (file_id == nil)
        then
            s = s..": "..value
        else
            local  file_str = ABCD_FileStrTable[file_id]
            
            if (file_str == nil)
            then
                file_str = string.format("FILE_%X", file_id)
            end
            
            s = s..": "..file_str.."\n"
        end
    else
        s = s..": "..value
    end
    
    return s
end

-- 返回消耗的数据长度和解析后的数据
--
function SerialParser(rx_data)
    --
    local  i, j
    local  s, s1, s2, s3, t
    local  module_id
    local  sub_id
    
    -- 查找标识
    i, j = string.find(rx_data, "^", 1, true)
    
    -- 普通数据?
    if (i == nil)
    then
        return #rx_data, rx_data
    end
    
    -- 先返回前面的普通数据
    if (i > 1)
    then
        s = string.sub(rx_data, 1, i-1)
        return #s, s
    end
    
    -- 等待完整行
    i, j = string.find(rx_data, "\n", 1, true)
    
    if (i == nil)
    then
        return 0, nil
    end
    
    s = string.sub(rx_data, 1, i)
    
    -- 数据匹配
    s1, s2, s3 = string.match(s, "%^(%x+)%-(%x+)%-(.+)")

    if (s1 == nil)
    then
        return #s, s
    end
    
    module_id = tonumber(s1, 16)
    sub_id = tonumber(s2, 16)
    
    t = ABCD_FormatModuleString(module_id)..": "..
        ABCD_FormatSubStringAndValue(module_id, sub_id, s3)
    
    return #s, t
end
