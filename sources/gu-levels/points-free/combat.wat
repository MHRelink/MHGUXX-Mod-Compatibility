;; 点数制-允许免素材 · 抗性、面板、伤害、格挡和命中
  (func $resist (type $t15) (param $p0 i32)
    (local $l1 i32)
    (local $l2 i32)
    (local $l3 i32)
    global.get $stack_pointer
    i32.const 16
    i32.sub
    local.tee $l1
    global.set $stack_pointer
    local.get $p0
    i32.const 1
    call $rm.rm_call_arg
    local.set $l2
    i32.const 0
    i32.load offset=341972
    local.set $l3
    block $B0
      block $B1
        block $B2
          block $B3
            block $B4
              local.get $l2
              i32.const 28
              i32.ne
              br_if $B4
              local.get $l3
              i32.const 16104
              i32.eq
              br_if $B3
            end
            local.get $l2
            i32.const 13
            i32.ne
            br_if $B2
            block $B5
              local.get $l3
              i32.const 16103
              i32.eq
              br_if $B5
              i32.const 0
              i32.load offset=341968
              i32.const 16212
              i32.ne
              br_if $B2
            end
            i32.const 0
            i32.load offset=341964
            i32.eqz
            br_if $B3
            i32.const 0
            i32.load offset=341960
            i32.const 1017
            i32.add
            local.get $l1
            i32.const 15
            i32.add
            i32.const 1
            call $rm.rm_guest_read_bytes
            br_if $B1
            local.get $l1
            i32.load8_u offset=15
            i32.const 8
            i32.and
            br_if $B2
          end
          local.get $p0
          i32.const 0
          call $rm.rm_call_arg
          call $f75
          i32.eqz
          br_if $B2
          local.get $p0
          i32.const 1
          call $rm.rm_call_set_result
          br_if $B0
        end
        local.get $l1
        i32.const 16
        i32.add
        global.set $stack_pointer
        return
      end
      i32.const 2
      i32.const 272099
      i32.const 47
      call $rm.rm_log
      unreachable
    end
    i32.const 2
    i32.const 271981
    i32.const 39
    call $rm.rm_log
    unreachable)

  (func $gather (type $t15) (param $p0 i32)
    (local $l1 i32)
    (local $l2 i32)
    (local $l3 i32)
    global.get $stack_pointer
    i32.const 16
    i32.sub
    local.tee $l1
    global.set $stack_pointer
    local.get $p0
    i32.const 0
    call $rm.rm_call_arg
    local.set $l2
    block $B0
      block $B1
        i32.const 0
        i32.load offset=341968
        i32.const 16208
        i32.ne
        br_if $B1
        local.get $l2
        call $f75
        i32.eqz
        br_if $B1
        block $B2
          block $B3
            block $B4
              block $B5
                local.get $l2
                i32.const 9478
                i32.add
                local.get $l1
                i32.const 12
                i32.add
                i32.const 2
                call $rm.rm_guest_read_bytes
                br_if $B5
                local.get $l1
                i32.load16_u offset=12
                i32.const 1
                i32.ne
                br_if $B1
                local.get $l2
                i32.const 9482
                i32.add
                local.get $l1
                i32.const 14
                i32.add
                i32.const 2
                call $rm.rm_guest_read_bytes
                br_if $B4
                local.get $l1
                i32.load16_u offset=14
                local.set $l3
                local.get $l2
                call $f60
                br_if $B2
                local.get $l3
                i32.const -85
                i32.add
                local.tee $l2
                i32.const 25
                i32.gt_u
                br_if $B3
                i32.const 1
                local.get $l2
                i32.shl
                i32.const 50331687
                i32.and
                i32.eqz
                br_if $B3
                br $B2
              end
              i32.const 2
              i32.const 272099
              i32.const 47
              call $rm.rm_log
              unreachable
            end
            i32.const 2
            i32.const 272099
            i32.const 47
            call $rm.rm_log
            unreachable
          end
          local.get $l3
          i32.const 312
          i32.ne
          br_if $B1
        end
        local.get $p0
        i32.const 1
        call $rm.rm_call_set_result
        br_if $B0
      end
      local.get $l1
      i32.const 16
      i32.add
      global.set $stack_pointer
      return
    end
    i32.const 2
    i32.const 271981
    i32.const 39
    call $rm.rm_log
    unreachable)

  (func $party (type $t15) (param $p0 i32)
    (local $l1 i32)
    (local $l2 i32)
    (local $l3 i32)
    (local $l4 i32)
    (local $l5 i32)
    (local $l6 i32)
    global.get $stack_pointer
    i32.const 16
    i32.sub
    local.tee $l1
    global.set $stack_pointer
    block $B0
      block $B1
        block $B2
          local.get $p0
          i32.const 1
          call $rm.rm_call_arg
          local.tee $l2
          i32.eqz
          br_if $B2
          block $B3
            block $B4
              block $B5
                local.get $l2
                i32.const 256
                i32.lt_u
                br_if $B5
                local.get $l2
                i32.const -335
                i32.add
                i32.const -2
                i32.lt_u
                br_if $B4
              end
              block $B6
                local.get $p0
                call $rm.rm_call_result
                br_if $B6
                local.get $p0
                i32.const 0
                call $rm.rm_call_arg
                call $f85
                local.tee $l3
                i32.const 0
                i32.lt_s
                br_if $B6
                block $B7
                  block $B8
                    local.get $l2
                    local.get $l3
                    i32.const 2
                    i32.shr_u
                    local.tee $l4
                    i32.const 12
                    i32.mul
                    local.tee $l5
                    i32.load16_u offset=274354
                    i32.eq
                    br_if $B8
                    local.get $l5
                    i32.const 274352
                    i32.add
                    local.set $l5
                    local.get $l3
                    i32.const 3
                    i32.and
                    local.tee $l6
                    i32.eqz
                    br_if $B7
                    local.get $l2
                    i32.const 10
                    i32.eq
                    br_if $B8
                    local.get $l2
                    local.get $l5
                    i32.load16_u offset=4
                    i32.eq
                    br_if $B8
                    local.get $l6
                    i32.const 1
                    i32.eq
                    br_if $B7
                    local.get $l2
                    local.get $l5
                    i32.load16_u offset=6
                    i32.ne
                    br_if $B7
                  end
                  local.get $p0
                  i32.const 1
                  call $rm.rm_call_set_result
                  i32.eqz
                  br_if $B6
                  i32.const 2
                  i32.const 271981
                  i32.const 39
                  call $rm.rm_log
                  unreachable
                end
                block $B9
                  block $B10
                    block $B11
                      local.get $l2
                      i32.const 333
                      i32.ne
                      br_if $B11
                      block $B12
                        local.get $l3
                        i32.const -30
                        i32.add
                        local.tee $l3
                        i32.const 9
                        i32.gt_u
                        br_if $B12
                        i32.const 1
                        local.get $l3
                        i32.shl
                        i32.const 515
                        i32.and
                        br_if $B9
                      end
                      local.get $l6
                      i32.const 3
                      i32.eq
                      br_if $B10
                      br $B2
                    end
                    block $B13
                      local.get $l6
                      i32.const 3
                      i32.ne
                      local.tee $l3
                      br_if $B13
                      local.get $l2
                      i32.const 171
                      i32.ne
                      br_if $B13
                      local.get $l4
                      i32.const 9
                      i32.eq
                      br_if $B9
                    end
                    local.get $l3
                    br_if $B6
                  end
                  local.get $l2
                  local.get $l5
                  i32.load16_u offset=10
                  i32.eq
                  br_if $B9
                  local.get $l2
                  local.get $l5
                  i32.load16_u offset=8
                  i32.ne
                  br_if $B6
                  local.get $p0
                  i32.const 0
                  call $rm.rm_call_arg
                  i32.const 392
                  i32.add
                  call $f65
                  i32.const 83
                  call $f88
                  br_if $B6
                end
                local.get $p0
                i32.const 1
                call $f81
              end
              i32.const 0
              i32.load offset=341968
              local.set $l3
              block $B14
                local.get $l2
                i32.const 251
                i32.ne
                br_if $B14
                local.get $l3
                i32.const 16215
                i32.eq
                br_if $B3
              end
              local.get $l2
              i32.const 253
              i32.ne
              br_if $B4
              local.get $l3
              i32.const 16214
              i32.eq
              br_if $B3
            end
            local.get $l2
            i32.const 258
            i32.ne
            br_if $B2
            i32.const 0
            i32.load offset=341972
            i32.const 16110
            i32.ne
            br_if $B2
          end
          local.get $p0
          i32.const 0
          call $rm.rm_call_arg
          local.set $l2
          i32.const 0
          i32.load offset=342204
          i32.const 25713496
          i32.add
          local.get $l1
          i32.const 12
          i32.add
          i32.const 4
          call $rm.rm_guest_read_bytes
          br_if $B1
          local.get $l2
          local.get $l1
          i32.load offset=12
          i32.const 128
          i32.add
          i32.ne
          br_if $B2
          local.get $p0
          i32.const 1
          call $rm.rm_call_set_result
          br_if $B0
        end
        local.get $l1
        i32.const 16
        i32.add
        global.set $stack_pointer
        return
      end
      i32.const 2
      i32.const 272099
      i32.const 47
      call $rm.rm_log
      unreachable
    end
    i32.const 2
    i32.const 271981
    i32.const 39
    call $rm.rm_log
    unreachable)

  (func $stats (type $t15) (param $p0 i32)
    (local $l1 i32)
    (local $l2 i32)
    (local $l3 i32)
    (local $l4 i32)
    global.get $stack_pointer
    i32.const 16
    i32.sub
    local.tee $l1
    global.set $stack_pointer
    block $B0
      block $B1
        block $B2
          local.get $p0
          i32.const 0
          call $rm.rm_call_arg
          local.tee $p0
          call $f78
          i32.eqz
          br_if $B2
          local.get $p0
          i32.const 826
          i32.add
          local.tee $l2
          local.get $l1
          i32.const 14
          i32.add
          i32.const 2
          call $rm.rm_guest_read_bytes
          br_if $B1
          local.get $l1
          i32.load16_s offset=14
          local.set $l3
          local.get $p0
          i32.const 826
          i32.const 0
          i32.load offset=341980
          i32.const 1600
          call $f94
          block $B3
            i32.const 0
            i32.load offset=341984
            i32.const 0
            i32.load offset=341980
            local.tee $l4
            i32.eq
            br_if $B3
            local.get $l4
            i32.const 1
            i32.lt_s
            br_if $B3
            local.get $l2
            local.get $l1
            i32.const 14
            i32.add
            i32.const 2
            call $rm.rm_guest_read_bytes
            br_if $B0
            local.get $l1
            local.get $l3
            i32.store
            local.get $l1
            local.get $l1
            i32.load16_s offset=14
            i32.store offset=4
            local.get $l1
            i32.const 0
            i32.load offset=341980
            i32.store offset=8
            i32.const 272317
            local.get $l1
            call $f52
            i32.const 0
            i32.const 0
            i32.load offset=341980
            i32.store offset=341984
          end
          block $B4
            i32.const 0
            i32.load offset=341968
            i32.const 16218
            i32.ne
            br_if $B4
            local.get $p0
            i32.const 828
            i32.const 100
            i32.const 100
            call $f94
          end
          block $B5
            block $B6
              block $B7
                block $B8
                  block $B9
                    block $B10
                      block $B11
                        i32.const 0
                        i32.load offset=341972
                        local.tee $l4
                        i32.const -16102
                        i32.add
                        br_table $B10 $B2 $B2 $B2 $B11 $B2 $B2 $B2 $B2 $B9 $B8 $B7 $B2 $B2 $B6 $B5 $B2 $B2 $B2 $B2 $B2 $B2 $B2 $B2 $B2 $B2 $B10 $B2 $B10 $B2
                      end
                      local.get $p0
                      i32.const 840
                      i32.const 20
                      i32.const 100
                      call $f94
                      local.get $p0
                      i32.const 842
                      i32.const 20
                      i32.const 100
                      call $f94
                      local.get $p0
                      i32.const 844
                      i32.const 20
                      i32.const 100
                      call $f94
                      local.get $p0
                      i32.const 846
                      i32.const 20
                      i32.const 100
                      call $f94
                      local.get $p0
                      i32.const 848
                      i32.const 20
                      i32.const 100
                      call $f94
                      br $B2
                    end
                    local.get $p0
                    i32.const 838
                    i32.const 120
                    i32.const 90
                    i32.const 50
                    local.get $l4
                    i32.const 16128
                    i32.eq
                    select
                    local.get $l4
                    i32.const 16102
                    i32.eq
                    select
                    i32.const 2000
                    call $f94
                    br $B2
                  end
                  local.get $p0
                  i32.const 840
                  i32.const 30
                  i32.const 100
                  call $f94
                  br $B2
                end
                local.get $p0
                i32.const 842
                i32.const 30
                i32.const 100
                call $f94
                br $B2
              end
              local.get $p0
              i32.const 848
              i32.const 30
              i32.const 100
              call $f94
              br $B2
            end
            local.get $p0
            i32.const 844
            i32.const 30
            i32.const 100
            call $f94
            br $B2
          end
          local.get $p0
          i32.const 846
          i32.const 30
          i32.const 100
          call $f94
        end
        local.get $l1
        i32.const 16
        i32.add
        global.set $stack_pointer
        return
      end
      i32.const 2
      i32.const 272099
      i32.const 47
      call $rm.rm_log
      unreachable
    end
    i32.const 2
    i32.const 272099
    i32.const 47
    call $rm.rm_log
    unreachable)

  (func $f94 (type $t10) (param $p0 i32) (param $p1 i32) (param $p2 i32) (param $p3 i32)
    (local $l4 i32)
    (local $l5 i32)
    (local $l6 i32)
    global.get $stack_pointer
    i32.const 16
    i32.sub
    local.tee $l4
    global.set $stack_pointer
    block $B0
      block $B1
        block $B2
          local.get $p1
          local.get $p0
          i32.add
          local.tee $l5
          local.get $l4
          i32.const 8
          i32.add
          i32.const 2
          call $rm.rm_guest_read_bytes
          br_if $B2
          block $B3
            local.get $p3
            local.get $p2
            local.get $l4
            i32.load16_s offset=8
            local.tee $l6
            i32.add
            local.tee $p2
            local.get $p3
            local.get $p2
            i32.lt_s
            select
            local.tee $p3
            local.get $l6
            i32.le_s
            br_if $B3
            local.get $l4
            local.get $p3
            i32.store16 offset=10
            local.get $l5
            local.get $l4
            i32.const 10
            i32.add
            i32.const 2
            call $rm.rm_guest_write_bytes
            br_if $B1
            local.get $l4
            i32.const 1
            i32.store offset=12
            local.get $p0
            local.get $p1
            i32.const 1
            i32.shl
            i32.add
            i32.const -708
            i32.add
            local.get $l4
            i32.const 12
            i32.add
            i32.const 4
            call $rm.rm_guest_write_bytes
            br_if $B0
          end
          local.get $l4
          i32.const 16
          i32.add
          global.set $stack_pointer
          return
        end
        i32.const 2
        i32.const 272099
        i32.const 47
        call $rm.rm_log
        unreachable
      end
      i32.const 2
      i32.const 272147
      i32.const 49
      call $rm.rm_log
      unreachable
    end
    i32.const 2
    i32.const 272147
    i32.const 49
    call $rm.rm_log
    unreachable)

  (func $f95 (type $t3) (param $p0 i32) (result i32)
    (local $l1 i32)
    global.get $stack_pointer
    i32.const 16
    i32.sub
    local.tee $l1
    global.set $stack_pointer
    block $B0
      local.get $p0
      local.get $l1
      i32.const 14
      i32.add
      i32.const 2
      call $rm.rm_guest_read_bytes
      i32.eqz
      br_if $B0
      i32.const 2
      i32.const 272099
      i32.const 47
      call $rm.rm_log
      unreachable
    end
    local.get $l1
    i32.load16_s offset=14
    local.set $p0
    local.get $l1
    i32.const 16
    i32.add
    global.set $stack_pointer
    local.get $p0)

  (func $recovery (type $t15) (param $p0 i32)
    (local $l1 i32)
    (local $l2 i32)
    (local $l3 i32)
    (local $l4 f32)
    (local $l5 f32)
    global.get $stack_pointer
    i32.const 16
    i32.sub
    local.tee $l1
    global.set $stack_pointer
    local.get $p0
    i32.const 0
    call $rm.rm_call_arg
    local.set $l2
    block $B0
      block $B1
        block $B2
          block $B3
            block $B4
              block $B5
                block $B6
                  block $B7
                    block $B8
                      i32.const 0
                      i32.load offset=341972
                      i32.const 16107
                      i32.ne
                      br_if $B8
                      local.get $l2
                      call $f75
                      i32.eqz
                      br_if $B8
                      i32.const 0
                      i32.load offset=341964
                      i32.eqz
                      br_if $B7
                      i32.const 0
                      i32.load offset=341960
                      i32.const 1015
                      i32.add
                      local.get $l1
                      i32.const 5
                      i32.add
                      i32.const 1
                      call $rm.rm_guest_read_bytes
                      br_if $B5
                      local.get $l1
                      i32.load8_u offset=5
                      i32.const 32
                      i32.and
                      br_if $B8
                      i32.const 0
                      i32.load offset=341964
                      i32.eqz
                      br_if $B7
                      i32.const 0
                      i32.load offset=341960
                      i32.const 1021
                      i32.add
                      local.get $l1
                      i32.const 6
                      i32.add
                      i32.const 1
                      call $rm.rm_guest_read_bytes
                      br_if $B4
                      local.get $l1
                      i32.load8_s offset=6
                      i32.const 0
                      i32.lt_s
                      br_if $B8
                      i32.const 0
                      i32.load offset=341964
                      i32.eqz
                      br_if $B7
                      i32.const 0
                      i32.load offset=341960
                      i32.const 1024
                      i32.add
                      local.get $l1
                      i32.const 7
                      i32.add
                      i32.const 1
                      call $rm.rm_guest_read_bytes
                      br_if $B3
                      local.get $l1
                      i32.load8_u offset=7
                      i32.const 2
                      i32.and
                      i32.eqz
                      br_if $B7
                    end
                    local.get $p0
                    call $rm.rm_call_next
                    i32.eqz
                    br_if $B6
                    i32.const 2
                    i32.const 272197
                    i32.const 31
                    call $rm.rm_log
                    unreachable
                  end
                  local.get $l2
                  i32.const 5096
                  i32.add
                  local.tee $l3
                  local.get $l1
                  i32.const 8
                  i32.add
                  i32.const 4
                  call $rm.rm_guest_read_bytes
                  br_if $B2
                  local.get $l1
                  f32.load offset=8
                  local.set $l4
                  local.get $p0
                  call $rm.rm_call_next
                  br_if $B1
                  local.get $l3
                  local.get $l1
                  i32.const 12
                  i32.add
                  i32.const 4
                  call $rm.rm_guest_read_bytes
                  br_if $B0
                  local.get $l1
                  f32.load offset=12
                  local.tee $l5
                  f32.const 0x0p+0 (;=0;)
                  f32.gt
                  i32.eqz
                  br_if $B6
                  local.get $l5
                  local.get $l4
                  f32.lt
                  i32.eqz
                  br_if $B6
                  local.get $l3
                  local.get $l5
                  local.get $l2
                  i32.const 28
                  i32.add
                  call $f61
                  f32.sub
                  local.tee $l5
                  f32.const 0x0p+0 (;=0;)
                  local.get $l5
                  f32.const 0x0p+0 (;=0;)
                  f32.gt
                  select
                  call $f62
                end
                local.get $l1
                i32.const 16
                i32.add
                global.set $stack_pointer
                return
              end
              i32.const 2
              i32.const 272099
              i32.const 47
              call $rm.rm_log
              unreachable
            end
            i32.const 2
            i32.const 272099
            i32.const 47
            call $rm.rm_log
            unreachable
          end
          i32.const 2
          i32.const 272099
          i32.const 47
          call $rm.rm_log
          unreachable
        end
        i32.const 2
        i32.const 272099
        i32.const 47
        call $rm.rm_log
        unreachable
      end
      i32.const 2
      i32.const 272197
      i32.const 31
      call $rm.rm_log
      unreachable
    end
    i32.const 2
    i32.const 272099
    i32.const 47
    call $rm.rm_log
    unreachable)

  (func $attack (type $t15) (param $p0 i32)
    (local $l1 i32)
    (local $l2 i32)
    (local $l3 i32)
    (local $l4 i32)
    (local $l5 i32)
    global.get $stack_pointer
    i32.const 16
    i32.sub
    local.tee $l1
    global.set $stack_pointer
    block $B0
      block $B1
        block $B2
          block $B3
            block $B4
              block $B5
                block $B6
                  block $B7
                    block $B8
                      block $B9
                        block $B10
                          block $B11
                            block $B12
                              block $B13
                                local.get $p0
                                i32.const 0
                                call $rm.rm_call_arg
                                local.tee $p0
                                call $f85
                                local.tee $l2
                                i32.const 0
                                i32.lt_s
                                br_if $B13
                                local.get $p0
                                i32.const 826
                                i32.add
                                local.tee $l3
                                local.get $l1
                                i32.const 12
                                i32.add
                                i32.const 2
                                call $rm.rm_guest_read_bytes
                                br_if $B12
                                local.get $l1
                                i32.load16_s offset=12
                                local.tee $l4
                                i32.const 1
                                i32.lt_s
                                br_if $B13
                                i32.const 11
                                local.set $l5
                                block $B14
                                  block $B15
                                    block $B16
                                      local.get $l2
                                      i32.const 3
                                      i32.and
                                      br_table $B14 $B15 $B15 $B16 $B15
                                    end
                                    i32.const 14
                                    i32.const 12
                                    local.get $l2
                                    i32.const 2
                                    i32.shr_u
                                    i32.const -11
                                    i32.add
                                    i32.const 3
                                    i32.lt_u
                                    select
                                    local.set $l5
                                    br $B14
                                  end
                                  i32.const 12
                                  local.set $l5
                                end
                                local.get $l1
                                local.get $l5
                                local.get $l4
                                i32.mul
                                i32.const 10
                                i32.div_u
                                local.tee $l2
                                i32.const 1600
                                local.get $l2
                                i32.const 1600
                                i32.lt_u
                                select
                                local.tee $l2
                                i32.store16 offset=12
                                local.get $l3
                                local.get $l1
                                i32.const 12
                                i32.add
                                i32.const 2
                                call $rm.rm_guest_write_bytes
                                br_if $B11
                                local.get $l2
                                local.get $l4
                                i32.eq
                                br_if $B13
                                local.get $l1
                                i32.const 1
                                i32.const 2
                                local.get $l2
                                local.get $l4
                                i32.gt_u
                                select
                                i32.store offset=12
                                local.get $p0
                                i32.const 944
                                i32.add
                                local.get $l1
                                i32.const 12
                                i32.add
                                i32.const 4
                                call $rm.rm_guest_write_bytes
                                br_if $B10
                              end
                              block $B17
                                local.get $p0
                                call $f78
                                i32.eqz
                                br_if $B17
                                i32.const 0
                                i32.load offset=341952
                                call $f98
                                i32.eqz
                                br_if $B17
                                local.get $p0
                                i32.const 826
                                i32.add
                                local.tee $l2
                                local.get $l1
                                i32.const 12
                                i32.add
                                i32.const 2
                                call $rm.rm_guest_read_bytes
                                br_if $B9
                                local.get $l1
                                i32.load16_s offset=12
                                local.set $l4
                                i32.const 0
                                i32.load offset=341956
                                i32.const 1236
                                i32.add
                                local.get $l1
                                i32.const 12
                                i32.add
                                i32.const 1
                                call $rm.rm_guest_read_bytes
                                br_if $B8
                                local.get $l4
                                i32.const 1
                                i32.lt_s
                                br_if $B17
                                block $B18
                                  block $B19
                                    i32.const 0
                                    i32.load offset=342000
                                    i32.eqz
                                    br_if $B19
                                    i32.const 0
                                    i32.load offset=341964
                                    i32.eqz
                                    br_if $B18
                                    local.get $l1
                                    i32.load8_u offset=12
                                    local.set $l5
                                    i32.const 0
                                    i32.load offset=341960
                                    i32.const 1030
                                    i32.add
                                    local.get $l1
                                    i32.const 12
                                    i32.add
                                    i32.const 1
                                    call $rm.rm_guest_read_bytes
                                    br_if $B7
                                    local.get $l1
                                    i32.load8_u offset=12
                                    i32.const 32
                                    i32.and
                                    i32.eqz
                                    br_if $B19
                                    i32.const 0
                                    i32.load offset=342000
                                    local.tee $l3
                                    i32.const 5
                                    local.get $l3
                                    i32.const 5
                                    i32.lt_s
                                    select
                                    local.get $l5
                                    i32.load8_u offset=277232
                                    local.tee $l5
                                    i32.mul
                                    local.get $l4
                                    i32.add
                                    local.get $l3
                                    i32.const 5
                                    local.get $l3
                                    i32.const 5
                                    i32.gt_s
                                    select
                                    i32.const -5
                                    i32.add
                                    local.get $l5
                                    i32.mul
                                    i32.const 1
                                    i32.shr_u
                                    i32.add
                                    local.set $l4
                                  end
                                  i32.const 0
                                  i32.load offset=341964
                                  i32.eqz
                                  br_if $B18
                                  i32.const 0
                                  i32.load offset=341960
                                  i32.const 1031
                                  i32.add
                                  local.get $l1
                                  i32.const 12
                                  i32.add
                                  i32.const 1
                                  call $rm.rm_guest_read_bytes
                                  br_if $B6
                                  block $B20
                                    local.get $l1
                                    i32.load8_u offset=12
                                    i32.const 8
                                    i32.and
                                    i32.eqz
                                    br_if $B20
                                    local.get $l4
                                    i32.const 100
                                    i32.add
                                    local.get $l4
                                    i32.const 0
                                    i32.load offset=341956
                                    call $f59
                                    i32.const 255
                                    i32.and
                                    i32.load8_u offset=277488
                                    select
                                    local.set $l4
                                  end
                                  i32.const 0
                                  i32.load offset=341964
                                  i32.eqz
                                  br_if $B18
                                  i32.const 0
                                  i32.load offset=341960
                                  i32.const 1031
                                  i32.add
                                  local.get $l1
                                  i32.const 12
                                  i32.add
                                  i32.const 1
                                  call $rm.rm_guest_read_bytes
                                  br_if $B5
                                  block $B21
                                    local.get $l1
                                    i32.load8_u offset=12
                                    i32.const 16
                                    i32.and
                                    i32.eqz
                                    br_if $B21
                                    local.get $p0
                                    i32.const 828
                                    i32.add
                                    local.tee $l3
                                    local.get $l1
                                    i32.const 12
                                    i32.add
                                    i32.const 2
                                    call $rm.rm_guest_read_bytes
                                    br_if $B4
                                    local.get $l1
                                    local.get $l1
                                    i32.load16_s offset=12
                                    local.tee $p0
                                    i32.const 70
                                    local.get $p0
                                    i32.const 70
                                    i32.lt_s
                                    select
                                    i32.const 30
                                    i32.add
                                    i32.store16 offset=12
                                    local.get $l3
                                    local.get $l1
                                    i32.const 12
                                    i32.add
                                    i32.const 2
                                    call $rm.rm_guest_write_bytes
                                    br_if $B3
                                    local.get $l4
                                    local.get $p0
                                    i32.const 70
                                    local.get $p0
                                    i32.const 70
                                    i32.gt_s
                                    select
                                    i32.const -70
                                    i32.add
                                    f64.convert_i32_u
                                    f64.const 0x1.2p+3 (;=9;)
                                    f64.mul
                                    f64.sqrt
                                    i32.trunc_sat_f64_s
                                    i32.add
                                    local.set $l4
                                  end
                                  i32.const 0
                                  i32.load offset=341964
                                  i32.eqz
                                  br_if $B18
                                  i32.const 0
                                  i32.load offset=341960
                                  i32.const 1030
                                  i32.add
                                  local.get $l1
                                  i32.const 12
                                  i32.add
                                  i32.const 1
                                  call $rm.rm_guest_read_bytes
                                  br_if $B2
                                  local.get $l1
                                  i32.load8_u offset=12
                                  i32.const 64
                                  i32.and
                                  i32.eqz
                                  br_if $B18
                                  i32.const 0
                                  i32.load offset=341952
                                  i32.const 10057
                                  i32.add
                                  local.get $l1
                                  i32.const 12
                                  i32.add
                                  i32.const 1
                                  call $rm.rm_guest_read_bytes
                                  br_if $B1
                                  local.get $l1
                                  i32.load8_u offset=12
                                  i32.const 1
                                  i32.and
                                  i32.eqz
                                  br_if $B18
                                  local.get $l4
                                  i32.const 6
                                  i32.mul
                                  i32.const 5
                                  i32.div_s
                                  local.set $l4
                                end
                                local.get $l1
                                local.get $l4
                                i32.const 32767
                                local.get $l4
                                i32.const 32767
                                i32.lt_s
                                select
                                i32.store16 offset=12
                                local.get $l2
                                local.get $l1
                                i32.const 12
                                i32.add
                                i32.const 2
                                call $rm.rm_guest_write_bytes
                                br_if $B0
                              end
                              local.get $l1
                              i32.const 16
                              i32.add
                              global.set $stack_pointer
                              return
                            end
                            i32.const 2
                            i32.const 272099
                            i32.const 47
                            call $rm.rm_log
                            unreachable
                          end
                          i32.const 2
                          i32.const 272147
                          i32.const 49
                          call $rm.rm_log
                          unreachable
                        end
                        i32.const 2
                        i32.const 272147
                        i32.const 49
                        call $rm.rm_log
                        unreachable
                      end
                      i32.const 2
                      i32.const 272099
                      i32.const 47
                      call $rm.rm_log
                      unreachable
                    end
                    i32.const 2
                    i32.const 272099
                    i32.const 47
                    call $rm.rm_log
                    unreachable
                  end
                  i32.const 2
                  i32.const 272099
                  i32.const 47
                  call $rm.rm_log
                  unreachable
                end
                i32.const 2
                i32.const 272099
                i32.const 47
                call $rm.rm_log
                unreachable
              end
              i32.const 2
              i32.const 272099
              i32.const 47
              call $rm.rm_log
              unreachable
            end
            i32.const 2
            i32.const 272099
            i32.const 47
            call $rm.rm_log
            unreachable
          end
          i32.const 2
          i32.const 272147
          i32.const 49
          call $rm.rm_log
          unreachable
        end
        i32.const 2
        i32.const 272099
        i32.const 47
        call $rm.rm_log
        unreachable
      end
      i32.const 2
      i32.const 272099
      i32.const 47
      call $rm.rm_log
      unreachable
    end
    i32.const 2
    i32.const 272147
    i32.const 49
    call $rm.rm_log
    unreachable)

  (func $f98 (type $t3) (param $p0 i32) (result i32)
    (local $l1 i32)
    (local $l2 i32)
    global.get $stack_pointer
    i32.const 16
    i32.sub
    local.tee $l1
    global.set $stack_pointer
    i32.const 0
    local.set $l2
    block $B0
      block $B1
        block $B2
          block $B3
            block $B4
              local.get $p0
              call $f75
              i32.eqz
              br_if $B4
              local.get $p0
              i32.const 5078
              i32.add
              local.get $l1
              i32.const 4
              i32.add
              i32.const 2
              call $rm.rm_guest_read_bytes
              br_if $B3
              local.get $l1
              i32.load16_s offset=4
              i32.const 1
              i32.lt_s
              br_if $B4
              local.get $p0
              i32.const 5068
              i32.add
              local.get $l1
              i32.const 7
              i32.add
              i32.const 1
              call $rm.rm_guest_read_bytes
              br_if $B2
              local.get $l1
              i32.load8_u offset=7
              i32.const 4
              i32.and
              br_if $B4
              i32.const 0
              local.set $l2
              i32.const 0
              i32.load offset=342204
              i32.const 25734544
              i32.add
              local.get $l1
              i32.const 8
              i32.add
              i32.const 4
              call $rm.rm_guest_read_bytes
              br_if $B1
              local.get $l1
              i32.load offset=8
              local.tee $p0
              i32.eqz
              br_if $B4
              local.get $p0
              i32.const 80
              i32.add
              local.get $l1
              i32.const 15
              i32.add
              i32.const 1
              call $rm.rm_guest_read_bytes
              br_if $B0
              local.get $l1
              i32.load8_u offset=15
              i32.const 2
              i32.eq
              local.set $l2
            end
            local.get $l1
            i32.const 16
            i32.add
            global.set $stack_pointer
            local.get $l2
            return
          end
          i32.const 2
          i32.const 272099
          i32.const 47
          call $rm.rm_log
          unreachable
        end
        i32.const 2
        i32.const 272099
        i32.const 47
        call $rm.rm_log
        unreachable
      end
      i32.const 2
      i32.const 272099
      i32.const 47
      call $rm.rm_log
      unreachable
    end
    i32.const 2
    i32.const 272099
    i32.const 47
    call $rm.rm_log
    unreachable)

  (func $f99 (type $t8) (result i32)
    (local $l0 i32)
    (local $l1 i32)
    global.get $stack_pointer
    i32.const 16
    i32.sub
    local.tee $l0
    global.set $stack_pointer
    block $B0
      i32.const 0
      i32.load offset=341956
      i32.const 1236
      i32.add
      local.get $l0
      i32.const 15
      i32.add
      i32.const 1
      call $rm.rm_guest_read_bytes
      i32.eqz
      br_if $B0
      i32.const 2
      i32.const 272099
      i32.const 47
      call $rm.rm_log
      unreachable
    end
    local.get $l0
    i32.load8_u offset=15
    local.set $l1
    local.get $l0
    i32.const 16
    i32.add
    global.set $stack_pointer
    local.get $l1)

  (func $stamina (type $t15) (param $p0 i32)
    (local $l1 i32)
    (local $l2 i32)
    (local $l3 i32)
    (local $l4 i32)
    (local $l5 f32)
    (local $l6 i32)
    (local $l7 f32)
    (local $l8 i32)
    (local $l9 f32)
    global.get $stack_pointer
    i32.const 32
    i32.sub
    local.tee $l1
    global.set $stack_pointer
    block $B0
      block $B1
        block $B2
          block $B3
            block $B4
              block $B5
                block $B6
                  block $B7
                    block $B8
                      block $B9
                        block $B10
                          local.get $p0
                          i32.const 0
                          call $rm.rm_call_arg
                          local.tee $l2
                          call $f75
                          br_if $B10
                          local.get $p0
                          call $rm.rm_call_next
                          i32.eqz
                          br_if $B9
                          i32.const 2
                          i32.const 272197
                          i32.const 31
                          call $rm.rm_log
                          unreachable
                        end
                        block $B11
                          local.get $l2
                          call $f98
                          br_if $B11
                          i32.const 0
                          i64.const 0
                          i64.store offset=341996 align=4
                          i32.const 0
                          i32.const -1
                          i32.store offset=341988
                          local.get $p0
                          call $rm.rm_call_next
                          i32.eqz
                          br_if $B9
                          i32.const 2
                          i32.const 272197
                          i32.const 31
                          call $rm.rm_log
                          unreachable
                        end
                        block $B12
                          block $B13
                            i32.const 0
                            i32.load offset=341964
                            i32.eqz
                            br_if $B13
                            i32.const 0
                            i32.load offset=341960
                            i32.const 1030
                            i32.add
                            local.get $l1
                            i32.const 16
                            i32.add
                            i32.const 1
                            call $rm.rm_guest_read_bytes
                            br_if $B8
                            local.get $l1
                            i32.load8_u offset=16
                            i32.const 64
                            i32.and
                            br_if $B12
                          end
                          i32.const 0
                          i32.const -1
                          i32.store offset=341988
                          local.get $p0
                          call $rm.rm_call_next
                          i32.eqz
                          br_if $B9
                          i32.const 2
                          i32.const 272197
                          i32.const 31
                          call $rm.rm_log
                          unreachable
                        end
                        local.get $l2
                        i32.const 10057
                        i32.add
                        local.get $l1
                        i32.const 16
                        i32.add
                        i32.const 1
                        call $rm.rm_guest_read_bytes
                        br_if $B7
                        local.get $l1
                        i32.load8_u offset=16
                        local.set $l3
                        local.get $l2
                        i32.const 10500
                        i32.add
                        local.tee $l4
                        local.get $l1
                        i32.const 16
                        i32.add
                        i32.const 4
                        call $rm.rm_guest_read_bytes
                        br_if $B6
                        local.get $l1
                        f32.load offset=16
                        local.set $l5
                        local.get $l2
                        i32.const 5088
                        i32.add
                        local.tee $l6
                        local.get $l1
                        i32.const 16
                        i32.add
                        i32.const 4
                        call $rm.rm_guest_read_bytes
                        br_if $B5
                        local.get $l1
                        f32.load offset=16
                        local.set $l7
                        block $B14
                          i32.const 0
                          i32.load offset=341988
                          local.get $l3
                          i32.const 1
                          i32.and
                          local.tee $l8
                          i32.eq
                          br_if $B14
                          i32.const 0
                          local.get $l8
                          i32.store offset=341988
                          local.get $l1
                          i32.const 0
                          i32.load offset=341956
                          i32.store offset=8
                          i32.const 0
                          i32.load offset=342204
                          i32.const 2554916
                          i32.add
                          local.get $l1
                          i32.const 8
                          i32.add
                          i32.const 1
                          i32.const 0
                          i32.const 0
                          i32.const 0
                          i32.const 0
                          local.get $l1
                          i32.const 12
                          i32.add
                          local.get $l1
                          i32.const 28
                          i32.add
                          local.get $l1
                          i32.const 16
                          i32.add
                          call $rm.rm_guest_call_fp
                          i32.const 1
                          i32.ne
                          br_if $B4
                        end
                        local.get $p0
                        call $rm.rm_call_next
                        br_if $B3
                        local.get $l4
                        local.get $l1
                        i32.const 16
                        i32.add
                        i32.const 4
                        call $rm.rm_guest_read_bytes
                        br_if $B2
                        local.get $l1
                        f32.load offset=16
                        local.set $l9
                        block $B15
                          local.get $l5
                          f32.const 0x0p+0 (;=0;)
                          f32.gt
                          i32.eqz
                          br_if $B15
                          local.get $l9
                          f32.const 0x0p+0 (;=0;)
                          f32.gt
                          i32.eqz
                          br_if $B9
                          local.get $l9
                          local.get $l5
                          f32.lt
                          i32.eqz
                          br_if $B9
                          i32.const 0
                          i32.load offset=341956
                          i32.const 1236
                          i32.add
                          local.get $l1
                          i32.const 16
                          i32.add
                          i32.const 1
                          call $rm.rm_guest_read_bytes
                          br_if $B1
                          block $B16
                            local.get $l1
                            i32.load8_u offset=16
                            i32.const 11
                            i32.ne
                            br_if $B16
                            local.get $l2
                            call $f65
                            i32.const 1220
                            i32.add
                            call $f65
                            local.set $p0
                            local.get $l1
                            local.get $l2
                            i32.store offset=4
                            local.get $p0
                            i32.const 0
                            i32.load offset=342204
                            i32.sub
                            local.get $l1
                            i32.const 4
                            i32.add
                            i32.const 1
                            call $f57
                            i32.const 1
                            i32.eq
                            br_if $B9
                          end
                          local.get $l1
                          local.get $l9
                          local.get $l9
                          f32.add
                          local.tee $l9
                          local.get $l5
                          f32.sub
                          f32.const 0x0p+0 (;=0;)
                          local.get $l9
                          local.get $l5
                          f32.gt
                          select
                          f32.store offset=16
                          local.get $l4
                          local.get $l1
                          i32.const 16
                          i32.add
                          i32.const 4
                          call $rm.rm_guest_write_bytes
                          i32.eqz
                          br_if $B9
                          i32.const 2
                          i32.const 272147
                          i32.const 49
                          call $rm.rm_log
                          unreachable
                        end
                        local.get $l3
                        i32.const 1
                        i32.and
                        i32.eqz
                        br_if $B9
                        local.get $l9
                        f32.const 0x0p+0 (;=0;)
                        f32.le
                        i32.eqz
                        br_if $B9
                        local.get $l1
                        local.get $l2
                        i32.store
                        i32.const 0
                        i32.load offset=342204
                        i32.const 2768324
                        i32.add
                        local.get $l1
                        i32.const 1
                        i32.const 0
                        i32.const 0
                        i32.const 0
                        i32.const 0
                        local.get $l1
                        i32.const 12
                        i32.add
                        local.get $l1
                        i32.const 28
                        i32.add
                        local.get $l1
                        i32.const 16
                        i32.add
                        call $rm.rm_guest_call_fp
                        i32.const 1
                        i32.ne
                        br_if $B0
                        local.get $l1
                        i32.load offset=12
                        br_if $B9
                        local.get $l6
                        local.get $l7
                        local.get $l6
                        call $f61
                        local.tee $l5
                        local.get $l7
                        local.get $l5
                        f32.lt
                        select
                        local.get $l2
                        i32.const 28
                        i32.add
                        call $f61
                        f32.sub
                        local.tee $l5
                        f32.const 0x0p+0 (;=0;)
                        local.get $l5
                        f32.const 0x0p+0 (;=0;)
                        f32.gt
                        select
                        call $f62
                      end
                      local.get $l1
                      i32.const 32
                      i32.add
                      global.set $stack_pointer
                      return
                    end
                    i32.const 2
                    i32.const 272099
                    i32.const 47
                    call $rm.rm_log
                    unreachable
                  end
                  i32.const 2
                  i32.const 272099
                  i32.const 47
                  call $rm.rm_log
                  unreachable
                end
                i32.const 2
                i32.const 272099
                i32.const 47
                call $rm.rm_log
                unreachable
              end
              i32.const 2
              i32.const 272099
              i32.const 47
              call $rm.rm_log
              unreachable
            end
            i32.const 2
            i32.const 272055
            i32.const 43
            call $rm.rm_log
            unreachable
          end
          i32.const 2
          i32.const 272197
          i32.const 31
          call $rm.rm_log
          unreachable
        end
        i32.const 2
        i32.const 272099
        i32.const 47
        call $rm.rm_log
        unreachable
      end
      i32.const 2
      i32.const 272099
      i32.const 47
      call $rm.rm_log
      unreachable
    end
    i32.const 2
    i32.const 272055
    i32.const 43
    call $rm.rm_log
    unreachable)

  (func $critical (type $t15) (param $p0 i32)
    (local $l1 i32)
    (local $l2 i32)
    (local $l3 i32)
    (local $l4 i32)
    (local $l5 i32)
    (local $l6 i32)
    (local $l7 i32)
    (local $l8 i32)
    global.get $stack_pointer
    i32.const 16
    i32.sub
    local.tee $l1
    global.set $stack_pointer
    local.get $p0
    i32.const 4
    call $rm.rm_call_arg
    local.set $l2
    local.get $p0
    i32.const 1
    call $rm.rm_call_arg
    local.set $l3
    block $B0
      block $B1
        block $B2
          block $B3
            block $B4
              block $B5
                block $B6
                  block $B7
                    block $B8
                      local.get $l2
                      call $f98
                      br_if $B8
                      local.get $p0
                      call $rm.rm_call_next
                      i32.eqz
                      br_if $B7
                      i32.const 2
                      i32.const 272197
                      i32.const 31
                      call $rm.rm_log
                      unreachable
                    end
                    block $B9
                      i32.const 0
                      i32.load offset=341956
                      call $f59
                      i32.const 255
                      i32.and
                      i32.const 18
                      i32.ne
                      br_if $B9
                      i32.const 0
                      i32.load8_u offset=342209
                      i32.const 1
                      i32.and
                      br_if $B9
                      i32.const 0
                      i32.const 269079
                      i32.const 28
                      call $rm.rm_log
                      i32.const 0
                      i32.const 1
                      i32.store8 offset=342209
                    end
                    block $B10
                      block $B11
                        block $B12
                          block $B13
                            local.get $l3
                            i32.const 50
                            i32.add
                            local.get $l1
                            i32.const 12
                            i32.add
                            i32.const 1
                            call $rm.rm_guest_read_bytes
                            br_if $B13
                            block $B14
                              local.get $l1
                              i32.load8_u offset=12
                              i32.const 2
                              i32.and
                              br_if $B14
                              local.get $p0
                              call $rm.rm_call_next
                              i32.eqz
                              br_if $B7
                              i32.const 2
                              i32.const 272197
                              i32.const 31
                              call $rm.rm_log
                              unreachable
                            end
                            local.get $l2
                            call $f102
                            local.set $l4
                            i32.const 0
                            local.set $l2
                            block $B15
                              i32.const 0
                              i32.load offset=341964
                              i32.eqz
                              br_if $B15
                              i32.const 0
                              local.set $l2
                              i32.const 0
                              i32.load offset=341960
                              i32.const 1031
                              i32.add
                              local.get $l1
                              i32.const 12
                              i32.add
                              i32.const 1
                              call $rm.rm_guest_read_bytes
                              br_if $B12
                              local.get $l1
                              i32.load8_u offset=12
                              i32.const 4
                              i32.and
                              i32.eqz
                              br_if $B15
                              i32.const 0
                              i32.load offset=341996
                              i32.eqz
                              br_if $B15
                              i32.const 0
                              local.set $l2
                              call $f103
                              i32.const 0
                              f64.load offset=342008
                              f64.ge
                              br_if $B15
                              i32.const 0
                              local.set $l2
                              i32.const 0
                              i32.load offset=341992
                              local.set $l5
                              i32.const 0
                              i32.load offset=341956
                              i32.const 1236
                              i32.add
                              local.get $l1
                              i32.const 12
                              i32.add
                              i32.const 1
                              call $rm.rm_guest_read_bytes
                              br_if $B11
                              local.get $l5
                              local.get $l1
                              i32.load8_u offset=12
                              i32.ne
                              br_if $B15
                              block $B16
                                i32.const 0
                                i32.load offset=341996
                                local.tee $l2
                                i32.const 0
                                i32.load offset=341992
                                i32.const 3
                                i32.mul
                                local.tee $l5
                                i32.const 277745
                                i32.add
                                i32.load8_u
                                i32.lt_s
                                br_if $B16
                                local.get $l4
                                i32.const 0
                                i32.ne
                                local.set $l6
                                i32.const 2
                                local.set $l2
                                br $B10
                              end
                              local.get $l2
                              local.get $l5
                              i32.const 277744
                              i32.add
                              i32.load8_u
                              i32.ge_s
                              local.set $l2
                            end
                            block $B17
                              local.get $l4
                              local.get $l2
                              i32.or
                              i32.eqz
                              br_if $B17
                              local.get $l4
                              i32.const 0
                              i32.ne
                              local.set $l6
                              br $B10
                            end
                            local.get $p0
                            call $rm.rm_call_next
                            i32.eqz
                            br_if $B7
                            i32.const 2
                            i32.const 272197
                            i32.const 31
                            call $rm.rm_log
                            unreachable
                          end
                          i32.const 2
                          i32.const 272099
                          i32.const 47
                          call $rm.rm_log
                          unreachable
                        end
                        i32.const 2
                        i32.const 272099
                        i32.const 47
                        call $rm.rm_log
                        unreachable
                      end
                      i32.const 2
                      i32.const 272099
                      i32.const 47
                      call $rm.rm_log
                      unreachable
                    end
                    local.get $l3
                    i32.const 144
                    i32.add
                    local.tee $l5
                    local.get $l1
                    i32.const 12
                    i32.add
                    i32.const 2
                    call $rm.rm_guest_read_bytes
                    br_if $B6
                    local.get $l1
                    i32.load16_u offset=12
                    local.set $l7
                    local.get $p0
                    i32.const 5
                    call $rm.rm_call_arg
                    local.set $l8
                    local.get $l1
                    local.get $l7
                    i32.const 50
                    i32.const 35
                    i32.const 0
                    local.get $l2
                    i32.const 1
                    i32.eq
                    select
                    local.get $l2
                    i32.const 2
                    i32.eq
                    select
                    i32.const 50
                    i32.const 0
                    local.get $l6
                    select
                    i32.add
                    i32.add
                    i32.store16 offset=12
                    local.get $l5
                    local.get $l1
                    i32.const 12
                    i32.add
                    i32.const 2
                    call $rm.rm_guest_write_bytes
                    br_if $B5
                    local.get $p0
                    call $rm.rm_call_next
                    local.set $p0
                    local.get $l1
                    local.get $l7
                    i32.store16 offset=12
                    local.get $l5
                    local.get $l1
                    i32.const 12
                    i32.add
                    i32.const 2
                    call $rm.rm_guest_write_bytes
                    br_if $B4
                    local.get $p0
                    br_if $B3
                    local.get $l8
                    i32.eqz
                    br_if $B7
                    local.get $l3
                    i32.const 84
                    i32.add
                    local.get $l1
                    i32.const 12
                    i32.add
                    i32.const 1
                    call $rm.rm_guest_read_bytes
                    br_if $B2
                    local.get $l1
                    i32.load8_u offset=12
                    i32.const 2
                    i32.ne
                    br_if $B7
                    local.get $l8
                    local.get $l1
                    i32.const 12
                    i32.add
                    i32.const 4
                    call $rm.rm_guest_read_bytes
                    br_if $B1
                    local.get $l1
                    f64.const 0x1.3333333333333p-3 (;=0.15;)
                    f64.const 0x1.999999999999ap-4 (;=0.1;)
                    f64.const 0x0p+0 (;=0;)
                    local.get $l2
                    i32.const 1
                    i32.eq
                    select
                    local.get $l2
                    i32.const 2
                    i32.eq
                    select
                    f64.const 0x1.999999999999ap-4 (;=0.1;)
                    f64.const 0x0p+0 (;=0;)
                    local.get $l4
                    i32.const 2
                    i32.eq
                    select
                    local.get $l1
                    f32.load offset=12
                    f64.promote_f32
                    f64.add
                    f64.add
                    f32.demote_f64
                    f32.store offset=12
                    local.get $l8
                    local.get $l1
                    i32.const 12
                    i32.add
                    i32.const 4
                    call $rm.rm_guest_write_bytes
                    br_if $B0
                  end
                  local.get $l1
                  i32.const 16
                  i32.add
                  global.set $stack_pointer
                  return
                end
                i32.const 2
                i32.const 272099
                i32.const 47
                call $rm.rm_log
                unreachable
              end
              i32.const 2
              i32.const 272147
              i32.const 49
              call $rm.rm_log
              unreachable
            end
            i32.const 2
            i32.const 272147
            i32.const 49
            call $rm.rm_log
            unreachable
          end
          i32.const 2
          i32.const 270568
          i32.const 18
          call $rm.rm_log
          unreachable
        end
        i32.const 2
        i32.const 272099
        i32.const 47
        call $rm.rm_log
        unreachable
      end
      i32.const 2
      i32.const 272099
      i32.const 47
      call $rm.rm_log
      unreachable
    end
    i32.const 2
    i32.const 272147
    i32.const 49
    call $rm.rm_log
    unreachable)

  (func $f102 (type $t3) (param $p0 i32) (result i32)
    (local $l1 i32)
    (local $l2 i32)
    global.get $stack_pointer
    i32.const 32
    i32.sub
    local.tee $l1
    global.set $stack_pointer
    i32.const 0
    local.set $l2
    block $B0
      block $B1
        block $B2
          block $B3
            block $B4
              block $B5
                i32.const 0
                i32.load offset=341964
                i32.eqz
                br_if $B5
                i32.const 0
                i32.load offset=341960
                i32.const 1030
                i32.add
                local.get $l1
                i32.const 16
                i32.add
                i32.const 1
                call $rm.rm_guest_read_bytes
                br_if $B4
                block $B6
                  local.get $l1
                  i32.load8_u offset=16
                  i32.const 2
                  i32.and
                  br_if $B6
                  i32.const 0
                  local.set $l2
                  i32.const 0
                  i32.load offset=341964
                  i32.eqz
                  br_if $B5
                  i32.const 0
                  local.set $l2
                  i32.const 0
                  i32.load offset=341960
                  i32.const 1030
                  i32.add
                  local.get $l1
                  i32.const 16
                  i32.add
                  i32.const 1
                  call $rm.rm_guest_read_bytes
                  br_if $B3
                  local.get $l1
                  i32.load8_u offset=16
                  i32.const 4
                  i32.and
                  i32.eqz
                  br_if $B5
                end
                local.get $p0
                i32.const 5092
                i32.add
                local.get $l1
                i32.const 16
                i32.add
                i32.const 4
                call $rm.rm_guest_read_bytes
                br_if $B2
                block $B7
                  local.get $l1
                  f32.load offset=16
                  f32.const 0x1.2cp+7 (;=150;)
                  f32.eq
                  br_if $B7
                  i32.const 0
                  local.set $l2
                  br $B5
                end
                local.get $l1
                local.get $p0
                i32.store offset=8
                i32.const 0
                local.set $l2
                i32.const 0
                i32.load offset=342204
                i32.const 2768324
                i32.add
                local.get $l1
                i32.const 8
                i32.add
                i32.const 1
                i32.const 0
                i32.const 0
                i32.const 0
                i32.const 0
                local.get $l1
                i32.const 12
                i32.add
                local.get $l1
                i32.const 28
                i32.add
                local.get $l1
                i32.const 16
                i32.add
                call $rm.rm_guest_call_fp
                i32.const 1
                i32.ne
                br_if $B1
                local.get $l1
                i32.load offset=12
                br_if $B5
                block $B8
                  i32.const 0
                  i32.load offset=341964
                  br_if $B8
                  i32.const 1
                  local.set $l2
                  br $B5
                end
                i32.const 0
                i32.load offset=341960
                i32.const 1030
                i32.add
                local.get $l1
                i32.const 16
                i32.add
                i32.const 1
                call $rm.rm_guest_read_bytes
                br_if $B0
                i32.const 2
                i32.const 1
                local.get $l1
                i32.load8_u offset=16
                i32.const 4
                i32.and
                select
                local.set $l2
              end
              local.get $l1
              i32.const 32
              i32.add
              global.set $stack_pointer
              local.get $l2
              return
            end
            i32.const 2
            i32.const 272099
            i32.const 47
            call $rm.rm_log
            unreachable
          end
          i32.const 2
          i32.const 272099
          i32.const 47
          call $rm.rm_log
          unreachable
        end
        i32.const 2
        i32.const 272099
        i32.const 47
        call $rm.rm_log
        unreachable
      end
      i32.const 2
      i32.const 272055
      i32.const 43
      call $rm.rm_log
      unreachable
    end
    i32.const 2
    i32.const 272099
    i32.const 47
    call $rm.rm_log
    unreachable)

  (func $f103 (type $t20) (result f64)
    (local $l0 i32)
    (local $l1 i32)
    (local $l2 i32)
    (local $l3 f64)
    global.get $stack_pointer
    i32.const 16
    i32.sub
    local.tee $l0
    global.set $stack_pointer
    block $B0
      block $B1
        block $B2
          block $B3
            i32.const 0
            i32.load offset=342204
            i32.const 34760548
            i32.add
            local.get $l0
            i32.const 12
            i32.add
            i32.const 4
            call $rm.rm_guest_read_bytes
            br_if $B3
            local.get $l0
            i32.load offset=12
            local.set $l1
            i32.const 0
            i32.load offset=342204
            i32.const 25734544
            i32.add
            local.get $l0
            i32.const 12
            i32.add
            i32.const 4
            call $rm.rm_guest_read_bytes
            br_if $B2
            local.get $l0
            i32.load offset=12
            local.set $l2
            block $B4
              block $B5
                local.get $l1
                br_if $B5
                f64.const 0x1.ep+5 (;=60;)
                local.set $l3
                br $B4
              end
              local.get $l1
              i32.const 56
              i32.add
              local.get $l0
              i32.const 12
              i32.add
              i32.const 4
              call $rm.rm_guest_read_bytes
              br_if $B1
              local.get $l0
              f32.load offset=12
              f64.promote_f32
              local.set $l3
            end
            local.get $l2
            i32.const 28
            i32.add
            local.get $l0
            i32.const 12
            i32.add
            i32.const 4
            call $rm.rm_guest_read_bytes
            br_if $B0
            local.get $l0
            i32.load offset=12
            local.set $l1
            local.get $l0
            i32.const 16
            i32.add
            global.set $stack_pointer
            local.get $l1
            f64.convert_i32_u
            f64.neg
            local.get $l3
            f64.const 0x1.ep+5 (;=60;)
            local.get $l3
            f64.const 0x1.ep+7 (;=240;)
            f64.le
            select
            f64.const 0x1.ep+5 (;=60;)
            local.get $l3
            f64.const 0x1p+0 (;=1;)
            f64.ge
            select
            f64.div
            return
          end
          i32.const 2
          i32.const 272099
          i32.const 47
          call $rm.rm_log
          unreachable
        end
        i32.const 2
        i32.const 272099
        i32.const 47
        call $rm.rm_log
        unreachable
      end
      i32.const 2
      i32.const 272099
      i32.const 47
      call $rm.rm_log
      unreachable
    end
    i32.const 2
    i32.const 272099
    i32.const 47
    call $rm.rm_log
    unreachable)

  (func $wolf_rank (type $t15) (param $p0 i32)
    (local $l1 i32)
    block $B0
      local.get $p0
      i32.const 0
      call $rm.rm_call_arg
      local.tee $l1
      call $f98
      i32.eqz
      br_if $B0
      local.get $l1
      call $f102
      local.tee $l1
      local.get $p0
      call $rm.rm_call_result
      i32.le_u
      br_if $B0
      local.get $p0
      local.get $l1
      call $rm.rm_call_set_result
      i32.eqz
      br_if $B0
      i32.const 2
      i32.const 271981
      i32.const 39
      call $rm.rm_log
      unreachable
    end)

  (func $damage (type $t15) (param $p0 i32)
    (local $l1 i32)
    (local $l2 i32)
    (local $l3 i32)
    (local $l4 i32)
    (local $l5 i32)
    (local $l6 i32)
    (local $l7 i32)
    (local $l8 i32)
    (local $l9 i32)
    (local $l10 i32)
    (local $l11 i32)
    (local $l12 i32)
    (local $l13 i32)
    (local $l14 f64)
    (local $l15 f64)
    global.get $stack_pointer
    i32.const 48
    i32.sub
    local.tee $l1
    global.set $stack_pointer
    i32.const 0
    i32.load offset=341952
    local.set $l2
    local.get $p0
    i32.const 1
    call $rm.rm_call_arg
    local.set $l3
    local.get $p0
    i32.const 2
    call $rm.rm_call_arg
    local.set $l4
    block $B0
      block $B1
        block $B2
          block $B3
            block $B4
              block $B5
                block $B6
                  block $B7
                    block $B8
                      block $B9
                        block $B10
                          block $B11
                            block $B12
                              block $B13
                                block $B14
                                  block $B15
                                    i32.const 0
                                    i32.load offset=341964
                                    i32.eqz
                                    br_if $B15
                                    i32.const 0
                                    i32.load offset=341960
                                    i32.const 1030
                                    i32.add
                                    local.get $l1
                                    i32.const 16
                                    i32.add
                                    i32.const 1
                                    call $rm.rm_guest_read_bytes
                                    br_if $B12
                                    block $B16
                                      local.get $l1
                                      i32.load8_s offset=16
                                      i32.const 0
                                      i32.lt_s
                                      br_if $B16
                                      i32.const 0
                                      i32.load offset=341964
                                      i32.eqz
                                      br_if $B15
                                      i32.const 0
                                      i32.load offset=341960
                                      i32.const 1031
                                      i32.add
                                      local.get $l1
                                      i32.const 16
                                      i32.add
                                      i32.const 1
                                      call $rm.rm_guest_read_bytes
                                      br_if $B11
                                      local.get $l1
                                      i32.load8_u offset=16
                                      i32.const 1
                                      i32.and
                                      br_if $B16
                                      i32.const 0
                                      i32.load offset=341964
                                      i32.eqz
                                      br_if $B15
                                      i32.const 0
                                      i32.load offset=341960
                                      i32.const 1031
                                      i32.add
                                      local.get $l1
                                      i32.const 16
                                      i32.add
                                      i32.const 1
                                      call $rm.rm_guest_read_bytes
                                      br_if $B10
                                      local.get $l1
                                      i32.load8_u offset=16
                                      i32.const 4
                                      i32.and
                                      i32.eqz
                                      br_if $B15
                                    end
                                    local.get $l2
                                    call $f98
                                    i32.eqz
                                    br_if $B15
                                    local.get $l3
                                    i32.const 109
                                    i32.add
                                    local.get $l1
                                    i32.const 16
                                    i32.add
                                    i32.const 1
                                    call $rm.rm_guest_read_bytes
                                    br_if $B9
                                    local.get $l1
                                    i32.load8_u offset=16
                                    i32.const 1
                                    i32.eq
                                    br_if $B14
                                  end
                                  local.get $p0
                                  call $rm.rm_call_next
                                  i32.eqz
                                  br_if $B13
                                  i32.const 2
                                  i32.const 272197
                                  i32.const 31
                                  call $rm.rm_log
                                  unreachable
                                end
                                local.get $l3
                                i32.const 16
                                i32.add
                                local.get $l1
                                i32.const 16
                                i32.add
                                i32.const 1
                                call $rm.rm_guest_read_bytes
                                br_if $B8
                                block $B17
                                  block $B18
                                    block $B19
                                      local.get $l1
                                      i32.load8_u offset=16
                                      br_if $B19
                                      local.get $l3
                                      i32.const 12
                                      i32.add
                                      local.get $l1
                                      i32.const 16
                                      i32.add
                                      i32.const 4
                                      call $rm.rm_guest_read_bytes
                                      i32.eqz
                                      br_if $B18
                                      i32.const 2
                                      i32.const 272099
                                      i32.const 47
                                      call $rm.rm_log
                                      unreachable
                                    end
                                    local.get $l3
                                    i32.const 110
                                    i32.add
                                    local.get $l1
                                    i32.const 16
                                    i32.add
                                    i32.const 1
                                    call $rm.rm_guest_read_bytes
                                    br_if $B7
                                    i32.const 0
                                    local.set $l5
                                    local.get $l1
                                    i32.load8_u offset=16
                                    br_if $B17
                                    local.get $l3
                                    i32.const 112
                                    i32.add
                                    local.get $l1
                                    i32.const 16
                                    i32.add
                                    i32.const 4
                                    call $rm.rm_guest_read_bytes
                                    br_if $B6
                                  end
                                  local.get $l1
                                  i32.load offset=16
                                  local.set $l5
                                end
                                local.get $l4
                                i32.const 5160
                                i32.add
                                local.tee $l4
                                local.get $l1
                                i32.const 16
                                i32.add
                                i32.const 4
                                call $rm.rm_guest_read_bytes
                                br_if $B5
                                block $B20
                                  block $B21
                                    local.get $l5
                                    local.get $l2
                                    i32.ne
                                    br_if $B21
                                    local.get $l1
                                    i32.load offset=16
                                    local.tee $l3
                                    i32.eqz
                                    br_if $B21
                                    i32.const 0
                                    i32.load8_u offset=342024
                                    i32.const 1
                                    i32.and
                                    i32.eqz
                                    br_if $B20
                                  end
                                  local.get $p0
                                  call $rm.rm_call_next
                                  i32.eqz
                                  br_if $B13
                                  i32.const 2
                                  i32.const 272197
                                  i32.const 31
                                  call $rm.rm_log
                                  unreachable
                                end
                                local.get $l3
                                i32.const 880
                                i32.add
                                local.get $l1
                                i32.const 16
                                i32.add
                                i32.const 4
                                call $rm.rm_guest_read_bytes
                                br_if $B4
                                local.get $l1
                                i32.load offset=16
                                local.set $l5
                                local.get $l3
                                i32.const 1160
                                i32.add
                                local.get $l1
                                i32.const 16
                                i32.add
                                i32.const 16
                                call $rm.rm_guest_read_bytes
                                br_if $B3
                                i32.const 0
                                i32.const 1
                                i32.store8 offset=342024
                                local.get $l1
                                i32.load16_s offset=30
                                local.set $l6
                                local.get $l1
                                i32.load16_s offset=28
                                local.set $l7
                                local.get $l1
                                i32.load16_s offset=26
                                local.set $l8
                                local.get $l1
                                i32.load16_s offset=24
                                local.set $l9
                                local.get $l1
                                i32.load16_s offset=22
                                local.set $l10
                                local.get $l1
                                i32.load16_s offset=20
                                local.set $l11
                                local.get $l1
                                i32.load16_s offset=18
                                local.set $l12
                                local.get $l1
                                i32.load16_s offset=16
                                local.set $l13
                                local.get $p0
                                call $rm.rm_call_next
                                local.set $p0
                                i32.const 0
                                i32.const 0
                                i32.store8 offset=342024
                                local.get $p0
                                br_if $B2
                                local.get $l5
                                i32.const 0
                                i32.lt_s
                                br_if $B13
                                local.get $l4
                                local.get $l1
                                i32.const 16
                                i32.add
                                i32.const 4
                                call $rm.rm_guest_read_bytes
                                br_if $B1
                                local.get $l3
                                local.get $l1
                                i32.load offset=16
                                i32.ne
                                br_if $B13
                                local.get $l2
                                call $f98
                                i32.eqz
                                br_if $B13
                                local.get $l5
                                local.get $l12
                                local.get $l13
                                i32.add
                                local.get $l11
                                i32.add
                                local.get $l10
                                i32.add
                                local.get $l9
                                i32.add
                                local.get $l8
                                i32.add
                                local.get $l7
                                i32.add
                                local.get $l6
                                i32.add
                                local.tee $p0
                                i32.const 0
                                local.get $p0
                                i32.const 0
                                i32.gt_s
                                select
                                i32.sub
                                local.tee $l4
                                local.get $l3
                                call $f106
                                local.get $p0
                                i32.sub
                                local.tee $p0
                                local.get $l4
                                local.get $p0
                                i32.lt_s
                                select
                                local.tee $l4
                                i32.const 1
                                i32.lt_s
                                br_if $B13
                                call $f99
                                local.set $p0
                                block $B22
                                  i32.const 346
                                  call $f89
                                  i32.eqz
                                  br_if $B22
                                  local.get $p0
                                  i32.const 3
                                  i32.mul
                                  i32.load8_u offset=277746
                                  local.tee $l3
                                  i32.eqz
                                  br_if $B22
                                  call $f103
                                  local.set $l14
                                  i32.const 0
                                  i32.load offset=341992
                                  local.set $l5
                                  i32.const 0
                                  local.get $p0
                                  i32.store offset=341992
                                  i32.const 0
                                  f64.load offset=342008
                                  local.set $l15
                                  i32.const 0
                                  local.get $l14
                                  local.get $l3
                                  f64.convert_i32_u
                                  f64.add
                                  f64.store offset=342008
                                  i32.const 0
                                  i32.const 1
                                  i32.const 0
                                  i32.load offset=341996
                                  i32.const 1
                                  i32.add
                                  i32.const 1
                                  local.get $l5
                                  local.get $p0
                                  i32.eq
                                  select
                                  local.get $l14
                                  local.get $l15
                                  f64.ge
                                  select
                                  i32.store offset=341996
                                end
                                block $B23
                                  i32.const 344
                                  call $f89
                                  local.tee $l3
                                  br_if $B23
                                  i32.const 343
                                  call $f89
                                  i32.eqz
                                  br_if $B13
                                end
                                loop $L24
                                  i32.const 0
                                  i32.load offset=342204
                                  i32.const 2607352
                                  i32.add
                                  local.get $l1
                                  i32.const 44
                                  i32.add
                                  i32.const 0
                                  i32.const 0
                                  i32.const 0
                                  i32.const 0
                                  i32.const 0
                                  local.get $l1
                                  i32.const 36
                                  i32.add
                                  local.get $l1
                                  i32.const 40
                                  i32.add
                                  local.get $l1
                                  i32.const 16
                                  i32.add
                                  call $rm.rm_guest_call_fp
                                  i32.const 1
                                  i32.ne
                                  br_if $B0
                                  local.get $l1
                                  i32.load offset=36
                                  local.tee $p0
                                  i32.const 65499
                                  i32.gt_u
                                  br_if $L24
                                end
                                i32.const 40
                                i32.const 20
                                local.get $l3
                                select
                                local.get $p0
                                i32.const 65535
                                i32.and
                                i32.const 100
                                i32.rem_u
                                i32.le_u
                                br_if $B13
                                local.get $l2
                                i32.const 5080
                                i32.add
                                call $f95
                                local.get $l2
                                i32.const 5078
                                i32.add
                                call $f95
                                i32.sub
                                local.tee $p0
                                i32.const 1
                                i32.lt_s
                                br_if $B13
                                local.get $l1
                                i32.const 0
                                i32.store offset=12
                                local.get $l1
                                local.get $l2
                                i32.store offset=4
                                local.get $l1
                                local.get $p0
                                i32.const 30
                                i32.const 20
                                local.get $l3
                                select
                                local.tee $l2
                                i32.const 15
                                i32.const 10
                                local.get $l3
                                select
                                local.get $l4
                                i32.mul
                                i32.const 100
                                i32.div_u
                                local.tee $l3
                                i32.const 1
                                local.get $l3
                                i32.const 1
                                i32.gt_u
                                select
                                local.tee $l3
                                local.get $l2
                                local.get $l3
                                i32.lt_u
                                select
                                local.tee $l2
                                local.get $p0
                                local.get $l2
                                i32.lt_u
                                select
                                i32.store offset=8
                                i32.const 2770204
                                local.get $l1
                                i32.const 4
                                i32.add
                                i32.const 3
                                call $f57
                                drop
                              end
                              local.get $l1
                              i32.const 48
                              i32.add
                              global.set $stack_pointer
                              return
                            end
                            i32.const 2
                            i32.const 272099
                            i32.const 47
                            call $rm.rm_log
                            unreachable
                          end
                          i32.const 2
                          i32.const 272099
                          i32.const 47
                          call $rm.rm_log
                          unreachable
                        end
                        i32.const 2
                        i32.const 272099
                        i32.const 47
                        call $rm.rm_log
                        unreachable
                      end
                      i32.const 2
                      i32.const 272099
                      i32.const 47
                      call $rm.rm_log
                      unreachable
                    end
                    i32.const 2
                    i32.const 272099
                    i32.const 47
                    call $rm.rm_log
                    unreachable
                  end
                  i32.const 2
                  i32.const 272099
                  i32.const 47
                  call $rm.rm_log
                  unreachable
                end
                i32.const 2
                i32.const 272099
                i32.const 47
                call $rm.rm_log
                unreachable
              end
              i32.const 2
              i32.const 272099
              i32.const 47
              call $rm.rm_log
              unreachable
            end
            i32.const 2
            i32.const 272099
            i32.const 47
            call $rm.rm_log
            unreachable
          end
          i32.const 2
          i32.const 272099
          i32.const 47
          call $rm.rm_log
          unreachable
        end
        i32.const 2
        i32.const 270568
        i32.const 18
        call $rm.rm_log
        unreachable
      end
      i32.const 2
      i32.const 272099
      i32.const 47
      call $rm.rm_log
      unreachable
    end
    i32.const 2
    i32.const 272055
    i32.const 43
    call $rm.rm_log
    unreachable)

  (func $f106 (type $t3) (param $p0 i32) (result i32)
    (local $l1 i32)
    (local $l2 i32)
    (local $l3 i32)
    (local $l4 i32)
    (local $l5 i32)
    (local $l6 i32)
    (local $l7 i32)
    (local $l8 i32)
    global.get $stack_pointer
    i32.const 16
    i32.sub
    local.tee $l1
    global.set $stack_pointer
    block $B0
      local.get $p0
      i32.const 1160
      i32.add
      local.get $l1
      i32.const 16
      call $rm.rm_guest_read_bytes
      br_if $B0
      local.get $l1
      i32.load16_s offset=2
      local.set $p0
      local.get $l1
      i32.load16_s
      local.set $l2
      local.get $l1
      i32.load16_s offset=4
      local.set $l3
      local.get $l1
      i32.load16_s offset=6
      local.set $l4
      local.get $l1
      i32.load16_s offset=8
      local.set $l5
      local.get $l1
      i32.load16_s offset=10
      local.set $l6
      local.get $l1
      i32.load16_s offset=12
      local.set $l7
      local.get $l1
      i32.load16_s offset=14
      local.set $l8
      local.get $l1
      i32.const 16
      i32.add
      global.set $stack_pointer
      local.get $l8
      local.get $l7
      local.get $l6
      local.get $l5
      local.get $l4
      local.get $l3
      local.get $l2
      local.get $p0
      i32.add
      i32.add
      i32.add
      i32.add
      i32.add
      i32.add
      i32.add
      return
    end
    i32.const 2
    i32.const 272099
    i32.const 47
    call $rm.rm_log
    unreachable)

  (func $contact (type $t15) (param $p0 i32)
    (local $l1 i32)
    (local $l2 i32)
    (local $l3 i32)
    (local $l4 i32)
    (local $l5 i32)
    (local $l6 i32)
    (local $l7 i64)
    global.get $stack_pointer
    i32.const 16
    i32.sub
    local.tee $l1
    global.set $stack_pointer
    local.get $p0
    i32.const 1
    call $rm.rm_call_arg
    local.set $l2
    block $B0
      block $B1
        block $B2
          block $B3
            block $B4
              block $B5
                block $B6
                  block $B7
                    block $B8
                      block $B9
                        block $B10
                          block $B11
                            local.get $p0
                            i32.const 2
                            call $rm.rm_call_arg
                            local.tee $l3
                            call $f98
                            i32.eqz
                            br_if $B11
                            i32.const 0
                            i32.load offset=341964
                            i32.eqz
                            br_if $B11
                            i32.const 0
                            i32.load offset=341960
                            i32.const 1030
                            i32.add
                            local.get $l1
                            i32.const 12
                            i32.add
                            i32.const 1
                            call $rm.rm_guest_read_bytes
                            br_if $B8
                            local.get $l1
                            i32.load8_u offset=12
                            i32.const 32
                            i32.and
                            br_if $B10
                          end
                          local.get $p0
                          call $rm.rm_call_next
                          i32.eqz
                          br_if $B9
                          i32.const 2
                          i32.const 272197
                          i32.const 31
                          call $rm.rm_log
                          unreachable
                        end
                        local.get $l2
                        i32.const 16
                        i32.add
                        local.get $l1
                        i32.const 12
                        i32.add
                        i32.const 1
                        call $rm.rm_guest_read_bytes
                        br_if $B7
                        i32.const 0
                        local.set $l4
                        block $B12
                          block $B13
                            block $B14
                              block $B15
                                local.get $l1
                                i32.load8_u offset=12
                                br_table $B12 $B15 $B14 $B12 $B14
                              end
                              local.get $l2
                              i32.const 12
                              i32.add
                              local.get $l1
                              i32.const 12
                              i32.add
                              i32.const 4
                              call $rm.rm_guest_read_bytes
                              i32.eqz
                              br_if $B13
                              i32.const 2
                              i32.const 272099
                              i32.const 47
                              call $rm.rm_log
                              unreachable
                            end
                            local.get $l2
                            i32.const 110
                            i32.add
                            local.get $l1
                            i32.const 12
                            i32.add
                            i32.const 1
                            call $rm.rm_guest_read_bytes
                            br_if $B6
                            local.get $l1
                            i32.load8_u offset=12
                            i32.const 1
                            i32.ne
                            br_if $B12
                            local.get $l2
                            i32.const 112
                            i32.add
                            local.get $l1
                            i32.const 12
                            i32.add
                            i32.const 4
                            call $rm.rm_guest_read_bytes
                            br_if $B5
                          end
                          local.get $l1
                          i32.load offset=12
                          local.set $l4
                        end
                        local.get $l3
                        i32.const 12776
                        i32.add
                        local.tee $l5
                        local.get $l1
                        i32.const 12
                        i32.add
                        i32.const 1
                        call $rm.rm_guest_read_bytes
                        br_if $B4
                        local.get $l1
                        i32.load8_u offset=12
                        local.set $l6
                        block $B16
                          block $B17
                            local.get $l4
                            br_if $B17
                            i64.const 0
                            local.set $l7
                            br $B16
                          end
                          local.get $l2
                          i32.const 52
                          i32.add
                          local.get $l1
                          i32.const 12
                          i32.add
                          i32.const 2
                          call $rm.rm_guest_read_bytes
                          br_if $B3
                          local.get $l4
                          i64.extend_i32_u
                          i64.const 16
                          i64.shl
                          local.get $l1
                          i64.load16_u offset=12
                          i64.or
                          local.set $l7
                        end
                        local.get $p0
                        call $rm.rm_call_next
                        br_if $B2
                        local.get $l5
                        local.get $l1
                        i32.const 12
                        i32.add
                        i32.const 1
                        call $rm.rm_guest_read_bytes
                        br_if $B1
                        local.get $l1
                        i32.load8_u offset=12
                        local.get $l6
                        i32.const 255
                        i32.and
                        i32.eq
                        br_if $B9
                        local.get $l3
                        i32.const 12768
                        i32.add
                        local.get $l1
                        i32.const 12
                        i32.add
                        i32.const 1
                        call $rm.rm_guest_read_bytes
                        br_if $B0
                        local.get $l1
                        i32.load8_u offset=12
                        i32.eqz
                        br_if $B9
                        i32.const 0
                        local.get $l7
                        i64.store offset=342032
                      end
                      local.get $l1
                      i32.const 16
                      i32.add
                      global.set $stack_pointer
                      return
                    end
                    i32.const 2
                    i32.const 272099
                    i32.const 47
                    call $rm.rm_log
                    unreachable
                  end
                  i32.const 2
                  i32.const 272099
                  i32.const 47
                  call $rm.rm_log
                  unreachable
                end
                i32.const 2
                i32.const 272099
                i32.const 47
                call $rm.rm_log
                unreachable
              end
              i32.const 2
              i32.const 272099
              i32.const 47
              call $rm.rm_log
              unreachable
            end
            i32.const 2
            i32.const 272099
            i32.const 47
            call $rm.rm_log
            unreachable
          end
          i32.const 2
          i32.const 272099
          i32.const 47
          call $rm.rm_log
          unreachable
        end
        i32.const 2
        i32.const 272197
        i32.const 31
        call $rm.rm_log
        unreachable
      end
      i32.const 2
      i32.const 272099
      i32.const 47
      call $rm.rm_log
      unreachable
    end
    i32.const 2
    i32.const 272099
    i32.const 47
    call $rm.rm_log
    unreachable)

  (func $manual (type $t15) (param $p0 i32)
    block $B0
      i32.const 0
      i32.load offset=342212
      i32.eqz
      br_if $B0
      local.get $p0
      i32.const 0
      call $rm.rm_call_arg
      i32.const 0
      i32.load offset=341952
      i32.ne
      br_if $B0
      local.get $p0
      i32.const 2
      call $rm.rm_call_arg
      i32.const 16
      i32.ne
      br_if $B0
      local.get $p0
      i32.const 3
      call $rm.rm_call_arg
      br_if $B0
      local.get $p0
      call $rm.rm_call_result
      local.set $p0
      i32.const 0
      i32.load offset=342212
      local.get $p0
      i32.const 0
      i32.ne
      i32.store
    end)

  (func $direction (type $t15) (param $p0 i32)
    (local $l1 i32)
    (local $l2 i32)
    (local $l3 i32)
    global.get $stack_pointer
    i32.const 16
    i32.sub
    local.tee $l1
    global.set $stack_pointer
    i32.const 0
    i32.load offset=342212
    local.set $l2
    local.get $l1
    i32.const -1
    i32.store offset=12
    block $B0
      block $B1
        i32.const 0
        i32.load offset=342028
        local.tee $l3
        i32.eqz
        br_if $B1
        local.get $l3
        i32.load8_u
        i32.const 1
        i32.ne
        br_if $B1
        local.get $l1
        i32.const 12
        i32.add
        local.set $l3
        local.get $p0
        i32.const 0
        call $rm.rm_call_arg
        call $f75
        br_if $B0
      end
      i32.const 0
      local.set $l3
    end
    i32.const 0
    local.get $l3
    i32.store offset=342212
    local.get $p0
    call $f110
    local.set $p0
    block $B2
      i32.const 0
      i32.load offset=342212
      i32.eqz
      br_if $B2
      local.get $l1
      i32.load offset=12
      br_if $B2
      local.get $p0
      i32.eqz
      br_if $B2
      i32.const 0
      i32.load offset=342028
      i32.const 1
      i32.store8 offset=1
    end
    i32.const 0
    local.get $l2
    i32.store offset=342212
    local.get $l1
    i32.const 16
    i32.add
    global.set $stack_pointer)

  (func $f110 (type $t3) (param $p0 i32) (result i32)
    (local $l1 i32)
    (local $l2 i32)
    (local $l3 i32)
    (local $l4 i32)
    (local $l5 i32)
    global.get $stack_pointer
    i32.const 16
    i32.sub
    local.tee $l1
    global.set $stack_pointer
    i32.const 0
    local.set $l2
    local.get $p0
    i32.const 0
    call $rm.rm_call_arg
    local.tee $l3
    i32.const 12820
    i32.add
    local.set $l4
    local.get $l1
    call $f42
    block $B0
      block $B1
        block $B2
          block $B3
            block $B4
              block $B5
                block $B6
                  block $B7
                    block $B8
                      block $B9
                        block $B10
                          block $B11
                            block $B12
                              block $B13
                                block $B14
                                  local.get $l3
                                  i32.eqz
                                  br_if $B14
                                  local.get $l3
                                  local.get $l1
                                  i32.load
                                  i32.eq
                                  br_if $B13
                                end
                                i32.const 0
                                local.set $l5
                                br $B12
                              end
                              local.get $l1
                              i32.load offset=8
                              i32.const 1029
                              i32.add
                              local.get $l1
                              i32.const 15
                              i32.add
                              i32.const 1
                              call $rm.rm_guest_read_bytes
                              br_if $B11
                              i32.const 0
                              local.set $l2
                              i32.const 0
                              local.set $l5
                              local.get $l1
                              i32.load8_u offset=15
                              i32.const 64
                              i32.and
                              i32.eqz
                              br_if $B12
                              local.get $l4
                              local.get $l1
                              i32.const 1
                              call $rm.rm_guest_read_bytes
                              br_if $B10
                              local.get $l1
                              i32.load8_u
                              local.set $l2
                              local.get $l4
                              local.get $l1
                              i32.const 2
                              call $rm.rm_guest_read_bytes
                              br_if $B9
                              local.get $l2
                              i32.const -1
                              i32.xor
                              i32.const 64
                              i32.and
                              local.set $l5
                              i32.const 0
                              local.set $l2
                              local.get $l1
                              i32.load16_u
                              i32.const 288
                              i32.and
                              i32.const 32
                              i32.ne
                              br_if $B12
                              local.get $l3
                              i32.const 5060
                              i32.add
                              local.get $l1
                              i32.const 4
                              call $rm.rm_guest_read_bytes
                              br_if $B8
                              local.get $l1
                              i32.load
                              i32.const 1236
                              i32.add
                              local.get $l1
                              i32.const 1
                              call $rm.rm_guest_read_bytes
                              br_if $B7
                              local.get $l1
                              i32.load8_u
                              i32.const 7
                              i32.ne
                              br_if $B12
                              local.get $l3
                              i32.const 9488
                              i32.add
                              local.get $l1
                              i32.const 1
                              call $rm.rm_guest_read_bytes
                              br_if $B6
                              local.get $l1
                              i32.load8_u
                              i32.const 16
                              i32.and
                              i32.eqz
                              br_if $B12
                              local.get $l3
                              i32.const 9482
                              i32.add
                              local.get $l1
                              i32.const 2
                              call $rm.rm_guest_read_bytes
                              br_if $B5
                              i32.const 32
                              i32.const 0
                              local.get $l1
                              i32.load16_s
                              i32.const -1
                              i32.gt_s
                              select
                              local.set $l2
                            end
                            block $B15
                              block $B16
                                local.get $l2
                                local.get $l5
                                i32.or
                                br_if $B16
                                local.get $p0
                                call $rm.rm_call_next
                                i32.eqz
                                br_if $B15
                                i32.const 2
                                i32.const 272197
                                i32.const 31
                                call $rm.rm_log
                                unreachable
                              end
                              local.get $l4
                              local.get $l1
                              i32.const 1
                              call $rm.rm_guest_read_bytes
                              br_if $B4
                              local.get $l1
                              local.get $l1
                              i32.load8_u
                              local.get $l5
                              i32.or
                              local.get $l2
                              i32.const -1
                              i32.xor
                              i32.and
                              i32.store8
                              local.get $l4
                              local.get $l1
                              i32.const 1
                              call $rm.rm_guest_write_bytes
                              br_if $B3
                              local.get $p0
                              call $rm.rm_call_next
                              local.set $l3
                              local.get $l4
                              local.get $l1
                              i32.const 1
                              call $rm.rm_guest_read_bytes
                              br_if $B2
                              local.get $l1
                              local.get $l1
                              i32.load8_u
                              local.get $l5
                              i32.const -1
                              i32.xor
                              i32.and
                              local.get $l2
                              i32.or
                              i32.store8
                              local.get $l4
                              local.get $l1
                              i32.const 1
                              call $rm.rm_guest_write_bytes
                              br_if $B1
                              local.get $l3
                              br_if $B0
                            end
                            local.get $p0
                            call $rm.rm_call_result
                            local.set $l2
                            local.get $l1
                            i32.const 16
                            i32.add
                            global.set $stack_pointer
                            local.get $l2
                            return
                          end
                          i32.const 2
                          i32.const 272099
                          i32.const 47
                          call $rm.rm_log
                          unreachable
                        end
                        i32.const 2
                        i32.const 272099
                        i32.const 47
                        call $rm.rm_log
                        unreachable
                      end
                      i32.const 2
                      i32.const 272099
                      i32.const 47
                      call $rm.rm_log
                      unreachable
                    end
                    i32.const 2
                    i32.const 272099
                    i32.const 47
                    call $rm.rm_log
                    unreachable
                  end
                  i32.const 2
                  i32.const 272099
                  i32.const 47
                  call $rm.rm_log
                  unreachable
                end
                i32.const 2
                i32.const 272099
                i32.const 47
                call $rm.rm_log
                unreachable
              end
              i32.const 2
              i32.const 272099
              i32.const 47
              call $rm.rm_log
              unreachable
            end
            i32.const 2
            i32.const 272099
            i32.const 47
            call $rm.rm_log
            unreachable
          end
          i32.const 2
          i32.const 272147
          i32.const 49
          call $rm.rm_log
          unreachable
        end
        i32.const 2
        i32.const 272099
        i32.const 47
        call $rm.rm_log
        unreachable
      end
      i32.const 2
      i32.const 272147
      i32.const 49
      call $rm.rm_log
      unreachable
    end
    i32.const 2
    i32.const 270568
    i32.const 18
    call $rm.rm_log
    unreachable)

  (func $guard (type $t15) (param $p0 i32)
    (local $l1 i32)
    (local $l2 i32)
    (local $l3 i32)
    (local $l4 i32)
    global.get $stack_pointer
    i32.const 48
    i32.sub
    local.tee $l1
    global.set $stack_pointer
    local.get $p0
    i32.const 0
    call $rm.rm_call_arg
    local.set $l2
    block $B0
      block $B1
        block $B2
          block $B3
            block $B4
              block $B5
                block $B6
                  i32.const 0
                  i32.load offset=1002928
                  i32.eqz
                  br_if $B6
                  i32.const 0
                  i32.load offset=1003020
                  i32.const 0
                  i32.load offset=1003056
                  i32.or
                  i32.eqz
                  br_if $B6
                  local.get $l2
                  i32.const 12824
                  i32.add
                  local.get $l1
                  i32.const 32
                  i32.add
                  i32.const 2
                  call $rm.rm_guest_read_bytes
                  br_if $B4
                  local.get $l2
                  local.get $l1
                  i32.load16_u offset=32
                  call $f112
                  i32.eqz
                  br_if $B6
                  local.get $l1
                  local.get $l2
                  i32.store offset=24
                  i32.const 0
                  i32.load offset=342204
                  i32.const 2604240
                  i32.add
                  local.get $l1
                  i32.const 24
                  i32.add
                  i32.const 1
                  i32.const 0
                  i32.const 0
                  i32.const 0
                  i32.const 0
                  local.get $l1
                  i32.const 28
                  i32.add
                  local.get $l1
                  i32.const 44
                  i32.add
                  local.get $l1
                  i32.const 32
                  i32.add
                  call $rm.rm_guest_call_fp
                  i32.const 1
                  i32.ne
                  br_if $B3
                  local.get $l1
                  i32.load offset=28
                  i32.const 1
                  i32.ne
                  br_if $B6
                  local.get $p0
                  i32.const 2
                  call $rm.rm_call_arg
                  local.set $l3
                  local.get $p0
                  i32.const 3
                  call $rm.rm_call_arg
                  local.set $l4
                  local.get $l3
                  i32.eqz
                  br_if $B6
                  local.get $l4
                  i32.eqz
                  br_if $B6
                  local.get $l3
                  local.get $l1
                  i32.const 32
                  i32.add
                  i32.const 4
                  call $rm.rm_guest_read_bytes
                  br_if $B2
                  local.get $l1
                  i32.load offset=32
                  i32.eqz
                  br_if $B6
                  i32.const 0
                  i32.const 1
                  i32.store8 offset=1000605
                  local.get $l1
                  i32.const 0
                  i32.store offset=32
                  local.get $l3
                  local.get $l1
                  i32.const 32
                  i32.add
                  i32.const 4
                  call $rm.rm_guest_write_bytes
                  br_if $B1
                  local.get $l1
                  i32.const 0
                  i32.store8 offset=32
                  local.get $l4
                  local.get $l1
                  i32.const 32
                  i32.add
                  i32.const 1
                  call $rm.rm_guest_write_bytes
                  br_if $B0
                  block $B7
                    block $B8
                      i32.const 0
                      i32.load offset=1003020
                      i32.eqz
                      br_if $B8
                      local.get $l2
                      i32.const 5080
                      i32.add
                      call $f95
                      local.get $l2
                      i32.const 5078
                      i32.add
                      call $f95
                      i32.sub
                      local.tee $l3
                      i32.const 1
                      i32.lt_s
                      br_if $B7
                      local.get $l1
                      i32.const 0
                      i32.store offset=20
                      local.get $l1
                      local.get $l2
                      i32.store offset=12
                      local.get $l1
                      local.get $l3
                      i32.const 10
                      local.get $l3
                      i32.const 10
                      i32.lt_u
                      select
                      i32.store offset=16
                      i32.const 2770204
                      local.get $l1
                      i32.const 12
                      i32.add
                      i32.const 3
                      call $f57
                      drop
                      br $B7
                    end
                    i32.const 0
                    i32.const 0
                    i32.load offset=1003056
                    i32.const 1
                    i32.shl
                    i32.store offset=1000576
                  end
                  local.get $p0
                  i32.const 1
                  call $rm.rm_call_skip
                  i32.eqz
                  br_if $B5
                  i32.const 2
                  i32.const 272021
                  i32.const 33
                  call $rm.rm_log
                  unreachable
                end
                block $B9
                  block $B10
                    i32.const 0
                    i32.load offset=342028
                    local.tee $l2
                    i32.eqz
                    br_if $B10
                    local.get $p0
                    i32.const 0
                    call $rm.rm_call_arg
                    call $f75
                    br_if $B9
                  end
                  local.get $p0
                  call $f110
                  i32.const 1
                  i32.ne
                  br_if $B5
                  local.get $p0
                  i32.const 0
                  call $rm.rm_call_arg
                  call $f113
                  br $B5
                end
                local.get $l2
                i32.const 1
                i32.store16 align=1
                local.get $p0
                call $f110
                local.set $l3
                local.get $l2
                i32.const 0
                i32.store8
                local.get $l3
                i32.const 1
                i32.ne
                br_if $B5
                local.get $p0
                i32.const 0
                call $rm.rm_call_arg
                call $f113
                local.get $l2
                i32.load8_u offset=1
                br_if $B5
                local.get $l2
                i32.const 1
                i32.store8 offset=2
              end
              local.get $l1
              i32.const 48
              i32.add
              global.set $stack_pointer
              return
            end
            i32.const 2
            i32.const 272099
            i32.const 47
            call $rm.rm_log
            unreachable
          end
          i32.const 2
          i32.const 272055
          i32.const 43
          call $rm.rm_log
          unreachable
        end
        i32.const 2
        i32.const 272099
        i32.const 47
        call $rm.rm_log
        unreachable
      end
      i32.const 2
      i32.const 272147
      i32.const 49
      call $rm.rm_log
      unreachable
    end
    i32.const 2
    i32.const 272147
    i32.const 49
    call $rm.rm_log
    unreachable)

  (func $f112 (type $t5) (param $p0 i32) (param $p1 i32) (result i32)
    (local $l2 i32)
    (local $l3 i32)
    (local $l4 i32)
    (local $l5 i32)
    global.get $stack_pointer
    i32.const 32
    i32.sub
    local.tee $l2
    global.set $stack_pointer
    i32.const 0
    local.set $l3
    block $B0
      i32.const 0
      i32.load offset=1003020
      i32.const 0
      i32.load offset=1003056
      i32.or
      i32.eqz
      br_if $B0
      local.get $p0
      call $f178
      i32.eqz
      br_if $B0
      i32.const 0
      local.set $l3
      local.get $p0
      call $f179
      local.set $l4
      block $B1
        block $B2
          i32.const 0
          i32.load offset=1003056
          i32.eqz
          br_if $B2
          block $B3
            local.get $l4
            br_table $B1 $B2 $B2 $B2 $B2 $B2 $B2 $B2 $B2 $B1 $B3
          end
          local.get $l4
          i32.const 44
          i32.eq
          br_if $B1
        end
        i32.const 0
        i32.load offset=1003020
        i32.eqz
        br_if $B0
        local.get $l4
        br_table $B1 $B1 $B0 $B0 $B0 $B0 $B0 $B0 $B0 $B0 $B0 $B0 $B0 $B0 $B0 $B0 $B0 $B0 $B0 $B0 $B0 $B1 $B0 $B0 $B0 $B0 $B0 $B0 $B0 $B0 $B0 $B0 $B0 $B0 $B0 $B1 $B0
      end
      local.get $p0
      local.get $l4
      call $f180
      i32.const 0
      local.set $l3
      i32.const 0
      i32.load8_u offset=1000605
      br_if $B0
      i32.const 0
      f64.load offset=1000504
      f64.const 0x1.cp+3 (;=14;)
      f64.ge
      br_if $B0
      block $B4
        block $B5
          block $B6
            block $B7
              block $B8
                block $B9
                  local.get $p0
                  i32.const 5088
                  i32.add
                  local.get $l2
                  i32.const 28
                  i32.add
                  i32.const 4
                  call $rm.rm_guest_read_bytes
                  br_if $B9
                  local.get $l2
                  f32.load offset=28
                  f32.const 0x1.2cp+7 (;=150;)
                  f32.lt
                  br_if $B0
                  local.get $p0
                  i32.const 12820
                  i32.add
                  local.get $l2
                  i32.const 28
                  i32.add
                  i32.const 2
                  call $rm.rm_guest_read_bytes
                  br_if $B8
                  local.get $l2
                  i32.load16_u offset=28
                  local.set $l5
                  local.get $p0
                  i32.const 12822
                  i32.add
                  local.get $l2
                  i32.const 28
                  i32.add
                  i32.const 1
                  call $rm.rm_guest_read_bytes
                  br_if $B7
                  local.get $l2
                  i32.load8_u offset=28
                  local.set $l4
                  local.get $p0
                  i32.const 12828
                  i32.add
                  local.get $l2
                  i32.const 28
                  i32.add
                  i32.const 2
                  call $rm.rm_guest_read_bytes
                  br_if $B6
                  local.get $l4
                  i32.const -25
                  i32.add
                  i32.const 255
                  i32.and
                  i32.const 5
                  i32.lt_u
                  br_if $B0
                  local.get $l2
                  i32.load16_s offset=28
                  i32.const 0
                  i32.lt_s
                  br_if $B0
                  local.get $l5
                  i32.const 256
                  i32.and
                  br_if $B0
                  local.get $l4
                  i32.const -58
                  i32.add
                  i32.const 255
                  i32.and
                  local.tee $l3
                  i32.const 13
                  i32.ge_u
                  br_if $B5
                  i32.const 5633
                  local.get $l3
                  i32.shr_u
                  i32.const 1
                  i32.and
                  i32.eqz
                  br_if $B5
                  br $B4
                end
                i32.const 2
                i32.const 272099
                i32.const 47
                call $rm.rm_log
                unreachable
              end
              i32.const 2
              i32.const 272099
              i32.const 47
              call $rm.rm_log
              unreachable
            end
            i32.const 2
            i32.const 272099
            i32.const 47
            call $rm.rm_log
            unreachable
          end
          i32.const 2
          i32.const 272099
          i32.const 47
          call $rm.rm_log
          unreachable
        end
        i32.const 1
        local.set $l3
        local.get $p0
        call $f183
        br_if $B0
        block $B10
          local.get $l5
          i32.const 32
          i32.and
          i32.eqz
          br_if $B10
          local.get $l2
          i32.const 171
          i32.store offset=24
          local.get $l2
          local.get $p0
          i32.store offset=20
          i32.const 2647236
          local.get $l2
          i32.const 20
          i32.add
          i32.const 2
          call $f57
          br_if $B10
          local.get $l2
          i32.const 317
          i32.store offset=16
          local.get $l2
          local.get $p0
          i32.store offset=12
          i32.const 2647236
          local.get $l2
          i32.const 12
          i32.add
          i32.const 2
          call $f57
          i32.eqz
          br_if $B4
        end
        local.get $p0
        i32.const 5280
        i32.add
        call $f67
        local.set $p0
        local.get $l5
        i32.const 64
        i32.and
        br_if $B0
        i32.const 21845
        i32.const 16384
        i32.const 0
        i32.load offset=1003020
        select
        local.get $p0
        local.get $p1
        i32.sub
        i32.extend16_s
        local.tee $l3
        local.get $l3
        i32.const 31
        i32.shr_s
        local.tee $l3
        i32.xor
        local.get $l3
        i32.sub
        i32.ge_u
        local.set $l3
        br $B0
      end
      i32.const 0
      local.set $l3
    end
    local.get $l2
    i32.const 32
    i32.add
    global.set $stack_pointer
    local.get $l3)

  (func $f113 (type $t15) (param $p0 i32)
    (local $l1 i32)
    (local $l2 i32)
    global.get $stack_pointer
    i32.const 176
    i32.sub
    local.tee $l1
    global.set $stack_pointer
    local.get $l1
    i32.const 8
    i32.add
    local.get $p0
    i32.const 14
    call $f114
    block $B0
      block $B1
        block $B2
          block $B3
            local.get $l1
            i32.load offset=36
            i32.eqz
            br_if $B3
            local.get $p0
            i32.const 11138
            i32.add
            local.get $l1
            i32.const 172
            i32.add
            i32.const 1
            call $rm.rm_guest_read_bytes
            br_if $B2
            local.get $l1
            i32.load8_u offset=172
            local.set $l2
            local.get $p0
            i32.const 11140
            i32.add
            local.get $l1
            i32.const 172
            i32.add
            i32.const 1
            call $rm.rm_guest_read_bytes
            br_if $B1
            local.get $l2
            i32.const 255
            i32.and
            local.get $l1
            i32.load8_u offset=172
            i32.ge_u
            br_if $B3
            local.get $l1
            local.get $p0
            i32.store
            i32.const 0
            i32.load offset=342204
            local.set $p0
            local.get $l1
            i32.const 1
            i32.store offset=4
            local.get $p0
            i32.const 2807028
            i32.add
            local.get $l1
            i32.const 2
            i32.const 0
            i32.const 0
            i32.const 0
            i32.const 0
            local.get $l1
            i32.const 168
            i32.add
            local.get $l1
            i32.const 172
            i32.add
            local.get $l1
            i32.const 8
            i32.add
            call $rm.rm_guest_call_fp
            i32.const 1
            i32.ne
            br_if $B0
          end
          local.get $l1
          i32.const 176
          i32.add
          global.set $stack_pointer
          return
        end
        i32.const 2
        i32.const 272099
        i32.const 47
        call $rm.rm_log
        unreachable
      end
      i32.const 2
      i32.const 272099
      i32.const 47
      call $rm.rm_log
      unreachable
    end
    i32.const 2
    i32.const 272055
    i32.const 43
    call $rm.rm_log
    unreachable)

  (func $f114 (type $t2) (param $p0 i32) (param $p1 i32) (param $p2 i32)
    (local $l3 i32)
    (local $l4 i32)
    global.get $stack_pointer
    i32.const 32
    i32.sub
    local.tee $l3
    global.set $stack_pointer
    block $B0
      block $B1
        block $B2
          i32.const 0
          i32.load8_u offset=998564
          i32.eqz
          br_if $B2
          i32.const 0
          i32.load offset=998568
          i32.eqz
          br_if $B2
          local.get $l3
          i32.const 16
          i32.add
          call $f42
          local.get $l3
          i32.load offset=20
          local.tee $l4
          i32.eqz
          br_if $B2
          local.get $l3
          i32.load offset=16
          local.get $p1
          i32.ne
          br_if $B2
          local.get $l4
          i32.const 332
          i32.add
          local.get $l3
          i32.const 28
          i32.add
          i32.const 4
          call $rm.rm_guest_read_bytes
          br_if $B0
          local.get $l3
          i32.load offset=28
          local.get $p2
          i32.ne
          br_if $B2
          local.get $p1
          i32.const 24446032
          i32.const 24448288
          local.get $p2
          i32.const 13
          i32.eq
          select
          call $f55
          i32.eqz
          br_if $B2
          local.get $l3
          local.get $l3
          i32.load offset=24
          i32.store offset=8
          local.get $l3
          local.get $l3
          i64.load offset=16 align=4
          i64.store
          local.get $p0
          local.get $l3
          call $f171
          call $f50
          br $B1
        end
        local.get $p0
        i32.const 0
        i32.const 160
        memory.fill
      end
      local.get $l3
      i32.const 32
      i32.add
      global.set $stack_pointer
      return
    end
    i32.const 2
    i32.const 272099
    i32.const 47
    call $rm.rm_log
    unreachable)

  (func $launch (type $t15) (param $p0 i32)
    block $B0
      i32.const 0
      i32.load offset=342028
      i32.eqz
      br_if $B0
      local.get $p0
      i32.const 0
      call $rm.rm_call_arg
      call $f75
      i32.eqz
      br_if $B0
      block $B1
        block $B2
          local.get $p0
          i32.const 2
          call $rm.rm_call_arg
          local.tee $p0
          i32.const 63
          i32.gt_s
          br_if $B2
          local.get $p0
          i32.const 25
          i32.gt_u
          br_if $B0
          i32.const 1
          local.get $p0
          i32.shl
          i32.const 33554512
          i32.and
          br_if $B1
          br $B0
        end
        block $B3
          local.get $p0
          i32.const -64
          i32.add
          br_table $B1 $B1 $B0 $B1 $B0 $B0 $B0 $B0 $B0 $B0 $B0 $B0 $B0 $B0 $B0 $B0 $B0 $B0 $B0 $B0 $B0 $B0 $B0 $B0 $B0 $B0 $B0 $B0 $B0 $B0 $B0 $B0 $B0 $B0 $B1 $B3
        end
        local.get $p0
        i32.const 141
        i32.eq
        br_if $B1
        local.get $p0
        i32.const 117
        i32.ne
        br_if $B0
      end
      i32.const 0
      i32.load offset=342028
      i32.const 1
      i32.store8 offset=3
    end)

  (func $settle (type $t15) (param $p0 i32)
    (local $l1 i32)
    (local $l2 i32)
    (local $l3 i64)
    (local $l4 f64)
    (local $l5 f64)
    global.get $stack_pointer
    i32.const 32
    i32.sub
    local.tee $l1
    global.set $stack_pointer
    block $B0
      block $B1
        block $B2
          block $B3
            block $B4
              block $B5
                block $B6
                  block $B7
                    local.get $p0
                    i32.const 0
                    call $rm.rm_call_arg
                    local.tee $l2
                    call $f98
                    i32.eqz
                    br_if $B7
                    i32.const 0
                    i32.load offset=341964
                    i32.eqz
                    br_if $B7
                    i32.const 0
                    i32.load offset=341960
                    i32.const 1030
                    i32.add
                    local.get $l1
                    i32.const 16
                    i32.add
                    i32.const 1
                    call $rm.rm_guest_read_bytes
                    br_if $B4
                    local.get $l1
                    i32.load8_u offset=16
                    i32.const 32
                    i32.and
                    i32.eqz
                    br_if $B7
                    i32.const 0
                    i64.load offset=342032
                    i64.eqz
                    br_if $B7
                    local.get $l2
                    i32.const 12768
                    i32.add
                    local.get $l1
                    i32.const 16
                    i32.add
                    i32.const 1
                    call $rm.rm_guest_read_bytes
                    br_if $B3
                    local.get $l1
                    i32.load8_u offset=16
                    br_if $B6
                  end
                  local.get $p0
                  call $rm.rm_call_next
                  i32.eqz
                  br_if $B5
                  i32.const 2
                  i32.const 272197
                  i32.const 31
                  call $rm.rm_log
                  unreachable
                end
                i32.const 0
                i64.load offset=342032
                local.set $l3
                i32.const 0
                i64.const 0
                i64.store offset=342032
                i32.const 0
                i32.load offset=342028
                local.set $l2
                i32.const 0
                local.get $l1
                i32.const 8
                i32.add
                i32.store offset=342028
                local.get $l1
                i32.const 0
                i32.store offset=8
                local.get $p0
                call $rm.rm_call_next
                local.set $p0
                i32.const 0
                local.get $l2
                i32.store offset=342028
                local.get $p0
                br_if $B2
                block $B8
                  block $B9
                    local.get $l1
                    i32.load8_u offset=10
                    i32.const 1
                    i32.ne
                    br_if $B9
                    i32.const 0
                    i32.load offset=341956
                    i32.const 1236
                    i32.add
                    local.get $l1
                    i32.const 16
                    i32.add
                    i32.const 1
                    call $rm.rm_guest_read_bytes
                    br_if $B1
                    local.get $l1
                    i32.load8_u offset=16
                    i32.load8_u offset=277232
                    i32.eqz
                    br_if $B9
                    i32.const 0
                    i64.load offset=342040
                    local.get $l3
                    i64.eq
                    br_if $B5
                    i32.const 0
                    i64.load offset=342048
                    local.get $l3
                    i64.eq
                    br_if $B5
                    i32.const 0
                    i64.load offset=342056
                    local.get $l3
                    i64.eq
                    br_if $B5
                    i32.const 0
                    i64.load offset=342064
                    local.get $l3
                    i64.eq
                    br_if $B5
                    i32.const 0
                    i64.load offset=342072
                    local.get $l3
                    i64.eq
                    br_if $B5
                    i32.const 0
                    i64.load offset=342080
                    local.get $l3
                    i64.eq
                    br_if $B5
                    i32.const 0
                    i64.load offset=342088
                    local.get $l3
                    i64.eq
                    br_if $B5
                    i32.const 0
                    i64.load offset=342096
                    local.get $l3
                    i64.eq
                    br_if $B5
                    i32.const 0
                    i64.load offset=342104
                    local.get $l3
                    i64.eq
                    br_if $B5
                    i32.const 0
                    i64.load offset=342112
                    local.get $l3
                    i64.eq
                    br_if $B5
                    i32.const 0
                    i64.load offset=342120
                    local.get $l3
                    i64.eq
                    br_if $B5
                    i32.const 0
                    i64.load offset=342128
                    local.get $l3
                    i64.eq
                    br_if $B5
                    i32.const 0
                    i64.load offset=342136
                    local.get $l3
                    i64.eq
                    br_if $B5
                    i32.const 0
                    i64.load offset=342144
                    local.get $l3
                    i64.eq
                    br_if $B5
                    i32.const 0
                    i64.load offset=342152
                    local.get $l3
                    i64.eq
                    br_if $B5
                    i32.const 0
                    i64.load offset=342160
                    local.get $l3
                    i64.eq
                    br_if $B5
                    i32.const 0
                    i64.load offset=342168
                    local.get $l3
                    i64.eq
                    br_if $B5
                    i32.const 0
                    i64.load offset=342176
                    local.get $l3
                    i64.eq
                    br_if $B5
                    i32.const 0
                    i64.load offset=342184
                    local.get $l3
                    i64.eq
                    br_if $B5
                    i32.const 0
                    i64.load offset=342192
                    local.get $l3
                    i64.eq
                    br_if $B5
                    i32.const 0
                    i32.load offset=342004
                    local.tee $p0
                    i32.const 3
                    i32.shl
                    i32.const 342040
                    i32.add
                    local.get $l3
                    i64.store
                    i32.const 0
                    local.get $p0
                    i32.const 1
                    i32.add
                    i32.const 20
                    i32.rem_s
                    i32.store offset=342004
                    call $f103
                    local.set $l4
                    block $B10
                      block $B11
                        i32.const 0
                        f64.load offset=342016
                        local.tee $l5
                        f64.const 0x0p+0 (;=0;)
                        f64.eq
                        br_if $B11
                        local.get $l4
                        local.get $l5
                        f64.lt
                        br_if $B5
                        i32.const 0
                        i32.load offset=342000
                        local.tee $p0
                        i32.const 10
                        i32.ne
                        br_if $B10
                        br $B5
                      end
                      i32.const 0
                      i32.load offset=342000
                      local.tee $p0
                      i32.const 10
                      i32.eq
                      br_if $B5
                    end
                    i32.const 0
                    local.get $p0
                    i32.const 1
                    i32.add
                    i32.store offset=342000
                    local.get $l4
                    f64.const 0x1p+0 (;=1;)
                    f64.add
                    local.set $l4
                    br $B8
                  end
                  local.get $l1
                  i32.load8_u offset=11
                  i32.const 1
                  i32.ne
                  br_if $B5
                  i32.const 0
                  i32.load offset=342000
                  i32.eqz
                  br_if $B5
                  i32.const 0
                  i32.const 0
                  i32.store offset=342000
                  f64.const 0x0p+0 (;=0;)
                  local.set $l4
                end
                i32.const 0
                local.get $l4
                f64.store offset=342016
                local.get $l1
                i32.const 0
                i32.load offset=341956
                i32.store offset=4
                i32.const 0
                i32.load offset=342204
                i32.const 2554916
                i32.add
                local.get $l1
                i32.const 4
                i32.add
                i32.const 1
                i32.const 0
                i32.const 0
                i32.const 0
                i32.const 0
                local.get $l1
                i32.const 12
                i32.add
                local.get $l1
                i32.const 28
                i32.add
                local.get $l1
                i32.const 16
                i32.add
                call $rm.rm_guest_call_fp
                i32.const 1
                i32.ne
                br_if $B0
              end
              local.get $l1
              i32.const 32
              i32.add
              global.set $stack_pointer
              return
            end
            i32.const 2
            i32.const 272099
            i32.const 47
            call $rm.rm_log
            unreachable
          end
          i32.const 2
          i32.const 272099
          i32.const 47
          call $rm.rm_log
          unreachable
        end
        i32.const 2
        i32.const 270568
        i32.const 18
        call $rm.rm_log
        unreachable
      end
      i32.const 2
      i32.const 272099
      i32.const 47
      call $rm.rm_log
      unreachable
    end
    i32.const 2
    i32.const 272055
    i32.const 43
    call $rm.rm_log
    unreachable)

  (func $melee (type $t15) (param $p0 i32)
    local.get $p0
    i32.const 0
    call $f118)

  (func $f118 (type $t17) (param $p0 i32) (param $p1 i32)
    (local $l2 i32)
    (local $l3 i32)
    (local $l4 i32)
    (local $l5 i32)
    (local $l6 i32)
    (local $l7 i32)
    global.get $stack_pointer
    i32.const 32
    i32.sub
    local.tee $l2
    global.set $stack_pointer
    local.get $p0
    i32.const 4
    i32.const 5
    local.get $p1
    select
    call $rm.rm_call_arg
    local.set $l3
    local.get $p0
    i32.const 1
    call $rm.rm_call_arg
    local.set $l4
    local.get $p0
    i32.const 2
    call $rm.rm_call_arg
    local.set $l5
    local.get $p0
    i32.const 3
    call $rm.rm_call_arg
    local.set $l6
    i32.const 0
    i32.load offset=342216
    local.set $l7
    local.get $l2
    i32.const 0
    i32.store8 offset=23
    local.get $l2
    i32.const 0
    i32.store16 offset=21 align=1
    local.get $l2
    local.get $p1
    i32.store8 offset=20
    local.get $l2
    i32.const 0
    i32.store offset=16
    local.get $l2
    local.get $l5
    i32.store offset=12
    local.get $l2
    local.get $l4
    i32.store offset=8
    local.get $l2
    local.get $l3
    i32.store offset=4
    i32.const 0
    local.set $p1
    block $B0
      local.get $l7
      i32.eqz
      br_if $B0
      local.get $l7
      i32.load offset=20
      i32.const 1
      i32.add
      local.set $p1
    end
    i32.const 0
    i32.const 0
    i32.store offset=342216
    local.get $l2
    local.get $p1
    i32.store offset=24
    block $B1
      block $B2
        block $B3
          local.get $l3
          call $f98
          i32.eqz
          br_if $B3
          local.get $l4
          i32.eqz
          br_if $B3
          local.get $l5
          i32.eqz
          br_if $B3
          local.get $l6
          i32.eqz
          br_if $B3
          local.get $l6
          i32.const 6
          i32.add
          local.get $l2
          i32.const 31
          i32.add
          i32.const 1
          call $rm.rm_guest_read_bytes
          br_if $B2
          local.get $l2
          local.get $l2
          i32.load8_u offset=31
          i32.store offset=16
          i32.const 0
          local.get $l2
          i32.const 4
          i32.add
          i32.store offset=342216
        end
        local.get $p0
        call $rm.rm_call_next
        local.set $p0
        i32.const 0
        local.get $l7
        i32.store offset=342216
        local.get $p0
        br_if $B1
        local.get $l2
        i32.const 32
        i32.add
        global.set $stack_pointer
        return
      end
      i32.const 2
      i32.const 272099
      i32.const 47
      call $rm.rm_log
      unreachable
    end
    i32.const 2
    i32.const 270568
    i32.const 18
    call $rm.rm_log
    unreachable)

  (func $shot (type $t15) (param $p0 i32)
    local.get $p0
    i32.const 1
    call $f118)

  (func $zone (type $t15) (param $p0 i32)
    (local $l1 i32)
    (local $l2 i32)
    (local $l3 i32)
    (local $l4 i32)
    (local $l5 i32)
    (local $l6 i32)
    global.get $stack_pointer
    i32.const 16
    i32.sub
    local.tee $l1
    global.set $stack_pointer
    block $B0
      block $B1
        block $B2
          i32.const 0
          i32.load offset=342216
          local.tee $l2
          i32.eqz
          br_if $B2
          local.get $l2
          i32.load8_u offset=17
          br_if $B2
          local.get $l2
          i32.load offset=20
          i32.const 15
          i32.gt_s
          br_if $B2
          local.get $p0
          i32.const 0
          call $rm.rm_call_arg
          local.get $l2
          i32.load offset=8
          i32.ne
          br_if $B2
          local.get $p0
          i32.const 1
          call $rm.rm_call_arg
          local.get $l2
          i32.load offset=12
          i32.ne
          br_if $B2
          local.get $l2
          i32.const 1
          i32.store8 offset=17
          local.get $p0
          call $rm.rm_call_result
          local.tee $l3
          i32.eqz
          br_if $B2
          i32.const 0
          local.set $l4
          i32.const 0
          i32.load offset=341956
          i32.const 1236
          i32.add
          local.get $l1
          i32.const 14
          i32.add
          i32.const 1
          call $rm.rm_guest_read_bytes
          br_if $B1
          local.get $l1
          i32.load8_u offset=14
          local.set $l5
          block $B3
            i32.const 0
            i32.load offset=341964
            i32.eqz
            br_if $B3
            i32.const 0
            local.set $l4
            i32.const 0
            i32.load offset=341960
            i32.const 1030
            i32.add
            local.get $l1
            i32.const 15
            i32.add
            i32.const 1
            call $rm.rm_guest_read_bytes
            br_if $B0
            local.get $l1
            i32.load8_u offset=15
            i32.const 1
            i32.and
            i32.eqz
            br_if $B3
            local.get $l5
            local.get $l2
            i32.load offset=4
            local.get $l2
            i32.load offset=8
            local.get $l2
            i32.load offset=12
            call $f121
            local.set $l4
          end
          i32.const 0
          local.set $l6
          block $B4
            local.get $l2
            i32.load8_u offset=16
            i32.const 1
            i32.ne
            br_if $B4
            local.get $l2
            i32.load
            local.get $l5
            local.get $l2
            i32.load offset=4
            call $f122
            local.set $l6
          end
          block $B5
            local.get $l4
            br_if $B5
            local.get $l6
            i32.eqz
            br_if $B2
          end
          local.get $l3
          local.get $l1
          i32.const 4
          i32.add
          i32.const 10
          call $f83
          local.get $l1
          local.get $l4
          local.get $l1
          i32.load8_u offset=4
          i32.add
          local.tee $l3
          i32.const 255
          local.get $l3
          i32.const 255
          i32.lt_u
          select
          i32.store8 offset=4
          local.get $l1
          local.get $l4
          local.get $l1
          i32.load8_u offset=5
          i32.add
          local.tee $l3
          i32.const 255
          local.get $l3
          i32.const 255
          i32.lt_u
          select
          i32.store8 offset=5
          local.get $l1
          i32.const 5
          i32.const 0
          local.get $l6
          select
          local.get $l4
          i32.add
          local.get $l1
          i32.load8_u offset=6
          i32.add
          local.tee $l4
          i32.const 255
          local.get $l4
          i32.const 255
          i32.lt_u
          select
          i32.store8 offset=6
          local.get $l2
          i32.load offset=20
          i32.const 4
          i32.shl
          i32.const 0
          i32.load offset=342220
          i32.add
          local.tee $l2
          local.get $l1
          i32.const 4
          i32.add
          i32.const 10
          call $f123
          local.get $p0
          local.get $l2
          call $f81
        end
        local.get $l1
        i32.const 16
        i32.add
        global.set $stack_pointer
        return
      end
      i32.const 2
      i32.const 272099
      i32.const 47
      call $rm.rm_log
      unreachable
    end
    i32.const 2
    i32.const 272099
    i32.const 47
    call $rm.rm_log
    unreachable)

  (func $f121 (type $t9) (param $p0 i32) (param $p1 i32) (param $p2 i32) (param $p3 i32) (result i32)
    (local $l4 i32)
    (local $l5 i32)
    (local $l6 i32)
    (local $l7 i32)
    (local $l8 i32)
    (local $l9 i32)
    (local $l10 f64)
    (local $l11 i64)
    (local $l12 i32)
    (local $l13 i32)
    (local $l14 i32)
    (local $l15 i32)
    (local $l16 i32)
    (local $l17 i32)
    (local $l18 i32)
    (local $l19 i32)
    (local $l20 i32)
    (local $l21 i64)
    (local $l22 i64)
    (local $l23 i64)
    (local $l24 i64)
    (local $l25 i32)
    (local $l26 i32)
    (local $l27 i32)
    (local $l28 i32)
    (local $l29 i32)
    (local $l30 i32)
    (local $l31 i32)
    global.get $stack_pointer
    i32.const 16
    i32.sub
    local.tee $l4
    global.set $stack_pointer
    block $B0
      local.get $p1
      i32.const 16
      i32.add
      local.get $l4
      i32.const 12
      i32.add
      i32.const 1
      call $rm.rm_guest_read_bytes
      br_if $B0
      local.get $l4
      i32.load8_u offset=12
      local.set $l5
      block $B1
        local.get $p1
        i32.const 58
        i32.add
        local.get $l4
        i32.const 12
        i32.add
        i32.const 1
        call $rm.rm_guest_read_bytes
        br_if $B1
        i32.const 0
        local.set $l6
        block $B2
          block $B3
            block $B4
              block $B5
                block $B6
                  block $B7
                    block $B8
                      block $B9
                        block $B10
                          block $B11
                            local.get $l4
                            i32.load8_u offset=12
                            local.tee $l7
                            i32.const 29
                            i32.eq
                            br_if $B11
                            local.get $l7
                            i32.const 66
                            i32.eq
                            br_if $B11
                            local.get $p0
                            i32.const 20
                            i32.mul
                            i32.const 278512
                            i32.add
                            local.tee $l8
                            i32.load offset=16
                            i32.eqz
                            br_if $B11
                            block $B12
                              block $B13
                                block $B14
                                  local.get $l5
                                  br_table $B14 $B11 $B13 $B11
                                end
                                local.get $p1
                                i32.const 12
                                i32.add
                                local.get $l4
                                i32.const 12
                                i32.add
                                i32.const 4
                                call $rm.rm_guest_read_bytes
                                br_if $B2
                                i32.const 0
                                local.set $l6
                                local.get $l4
                                i32.load offset=12
                                i32.const 0
                                i32.load offset=341952
                                i32.eq
                                br_if $B12
                                br $B11
                              end
                              local.get $p1
                              i32.const 110
                              i32.add
                              local.get $l4
                              i32.const 12
                              i32.add
                              i32.const 1
                              call $rm.rm_guest_read_bytes
                              br_if $B3
                              local.get $l4
                              i32.load8_u offset=12
                              br_if $B11
                              local.get $p1
                              i32.const 112
                              i32.add
                              local.get $l4
                              i32.const 12
                              i32.add
                              i32.const 4
                              call $rm.rm_guest_read_bytes
                              br_if $B4
                              i32.const 0
                              local.set $l6
                              local.get $l4
                              i32.load offset=12
                              i32.const 0
                              i32.load offset=341952
                              i32.ne
                              br_if $B11
                            end
                            i32.const 0
                            local.set $l6
                            i32.const 0
                            i32.load offset=342204
                            i32.const 25501664
                            i32.add
                            local.get $l4
                            i32.const 12
                            i32.add
                            i32.const 4
                            call $rm.rm_guest_read_bytes
                            br_if $B5
                            local.get $l4
                            i32.load offset=12
                            local.tee $l7
                            i32.eqz
                            br_if $B11
                            i32.const 0
                            i32.load offset=341952
                            i32.const 4180
                            i32.add
                            local.get $l4
                            i32.const 12
                            i32.add
                            i32.const 1
                            call $rm.rm_guest_read_bytes
                            br_if $B6
                            local.get $l4
                            i32.load8_u offset=12
                            local.set $l9
                            call $f103
                            f64.const 0x1.ep+5 (;=60;)
                            f64.mul
                            f64.floor
                            local.set $l10
                            block $B15
                              block $B16
                                local.get $l9
                                i32.const 0
                                i32.load offset=3233856
                                i32.ne
                                br_if $B16
                                i32.const 0
                                i32.load offset=3233860
                                local.get $p0
                                i32.eq
                                br_if $B15
                              end
                              i32.const 3110336
                              i32.const 0
                              i32.const 123520
                              memory.fill
                              i32.const 0
                              local.get $p0
                              i32.store offset=3233860
                              i32.const 0
                              local.get $l9
                              i32.store offset=3233856
                            end
                            local.get $l10
                            i64.trunc_sat_f64_s
                            local.set $l11
                            local.get $p2
                            i32.const 4180
                            i32.add
                            local.set $l12
                            local.get $p2
                            i32.const 46576
                            i32.add
                            local.set $l13
                            local.get $p2
                            i32.const 5160
                            i32.add
                            local.set $l14
                            local.get $l7
                            i32.const 28
                            i32.add
                            local.set $l15
                            i32.const 3110432
                            local.set $l16
                            i32.const 3110336
                            local.set $l17
                            i32.const 0
                            local.set $l18
                            i32.const 0
                            local.set $l19
                            i32.const 0
                            local.set $p0
                            loop $L17
                              block $B18
                                block $B19
                                  block $B20
                                    local.get $l15
                                    local.get $p0
                                    i32.const 2
                                    i32.shl
                                    i32.add
                                    local.get $l4
                                    i32.const 12
                                    i32.add
                                    i32.const 4
                                    call $rm.rm_guest_read_bytes
                                    br_if $B20
                                    local.get $p0
                                    i32.const 12352
                                    i32.mul
                                    local.tee $l20
                                    i32.const 3110336
                                    i32.add
                                    local.set $l7
                                    local.get $l4
                                    i32.load offset=12
                                    local.set $l6
                                    i32.const 1
                                    local.set $l5
                                    local.get $l20
                                    i32.load offset=3110336
                                    local.tee $l20
                                    i32.eqz
                                    br_if $B18
                                    block $B21
                                      block $B22
                                        block $B23
                                          block $B24
                                            block $B25
                                              local.get $l6
                                              local.get $l20
                                              i32.ne
                                              br_if $B25
                                              local.get $l6
                                              i32.const 5160
                                              i32.add
                                              local.get $l4
                                              i32.const 12
                                              i32.add
                                              i32.const 4
                                              call $rm.rm_guest_read_bytes
                                              br_if $B21
                                              local.get $l4
                                              i32.load offset=12
                                              local.tee $l20
                                              local.get $l7
                                              i32.load offset=4
                                              i32.ne
                                              br_if $B25
                                              local.get $l20
                                              i32.const 438
                                              i32.add
                                              local.get $l4
                                              i32.const 12
                                              i32.add
                                              i32.const 2
                                              call $rm.rm_guest_read_bytes
                                              br_if $B22
                                              local.get $l7
                                              i32.load offset=8
                                              local.get $l4
                                              i32.load16_u offset=12
                                              i32.ne
                                              br_if $B25
                                              local.get $l6
                                              i32.const 4180
                                              i32.add
                                              local.get $l4
                                              i32.const 12
                                              i32.add
                                              i32.const 1
                                              call $rm.rm_guest_read_bytes
                                              br_if $B23
                                              local.get $l4
                                              i32.load8_u offset=12
                                              local.get $l9
                                              i32.ne
                                              br_if $B25
                                              local.get $l7
                                              i32.load offset=4
                                              i32.const 880
                                              i32.add
                                              call $f65
                                              i32.const 0
                                              i32.gt_s
                                              br_if $B24
                                            end
                                            local.get $l7
                                            i32.const 0
                                            i32.store
                                            br $B18
                                          end
                                          local.get $l7
                                          i32.load
                                          i32.eqz
                                          br_if $B18
                                          local.get $l8
                                          i32.load
                                          i32.eqz
                                          br_if $B19
                                          local.get $l7
                                          i64.load offset=48
                                          local.set $l21
                                          block $B26
                                            local.get $l7
                                            i64.load offset=32
                                            i64.const 2
                                            i64.add
                                            local.tee $l22
                                            local.get $l11
                                            i64.gt_s
                                            br_if $B26
                                            local.get $l7
                                            i64.load offset=40
                                            local.set $l23
                                            loop $L27
                                              block $B28
                                                local.get $l22
                                                local.tee $l24
                                                local.get $l21
                                                i64.lt_s
                                                br_if $B28
                                                local.get $l7
                                                i32.const -1
                                                i32.store offset=12
                                              end
                                              block $B29
                                                block $B30
                                                  local.get $l24
                                                  local.get $l23
                                                  i64.lt_s
                                                  br_if $B30
                                                  block $B31
                                                    local.get $l7
                                                    i32.load offset=16
                                                    local.tee $l5
                                                    i32.const 2
                                                    i32.lt_s
                                                    br_if $B31
                                                    local.get $l7
                                                    local.get $l5
                                                    i32.const -2
                                                    i32.add
                                                    i32.store offset=16
                                                    br $B30
                                                  end
                                                  block $B32
                                                    local.get $l7
                                                    i32.load offset=20
                                                    local.tee $l5
                                                    i32.const 2
                                                    i32.lt_s
                                                    br_if $B32
                                                    local.get $l7
                                                    local.get $l5
                                                    i32.const -2
                                                    i32.add
                                                    i32.store offset=20
                                                    br $B30
                                                  end
                                                  local.get $l7
                                                  i32.const 600
                                                  i32.store offset=20
                                                  i32.const 0
                                                  local.set $l25
                                                  local.get $l8
                                                  i32.const 4
                                                  i32.const 8
                                                  local.get $l7
                                                  i32.load offset=12
                                                  local.tee $l26
                                                  i32.const 0
                                                  i32.lt_s
                                                  select
                                                  i32.add
                                                  local.set $l27
                                                  local.get $l26
                                                  local.set $l28
                                                  local.get $l16
                                                  local.set $l5
                                                  i32.const 0
                                                  local.set $l29
                                                  loop $L33
                                                    local.get $l5
                                                    i32.const -32
                                                    i32.add
                                                    local.tee $l30
                                                    i32.load
                                                    local.set $l20
                                                    block $B34
                                                      block $B35
                                                        local.get $l26
                                                        i32.const 0
                                                        i32.lt_s
                                                        local.tee $l31
                                                        br_if $B35
                                                        local.get $l28
                                                        br_if $B34
                                                      end
                                                      local.get $l30
                                                      local.get $l20
                                                      local.get $l27
                                                      i32.load
                                                      i32.sub
                                                      local.tee $l20
                                                      i32.const 0
                                                      local.get $l20
                                                      i32.const 0
                                                      i32.gt_s
                                                      select
                                                      local.tee $l20
                                                      i32.store
                                                    end
                                                    local.get $l5
                                                    i32.load
                                                    local.set $l30
                                                    block $B36
                                                      block $B37
                                                        local.get $l31
                                                        br_if $B37
                                                        local.get $l26
                                                        local.get $l29
                                                        i32.const 1
                                                        i32.or
                                                        i32.ne
                                                        br_if $B36
                                                      end
                                                      local.get $l5
                                                      local.get $l30
                                                      local.get $l27
                                                      i32.load
                                                      i32.sub
                                                      local.tee $l30
                                                      i32.const 0
                                                      local.get $l30
                                                      i32.const 0
                                                      i32.gt_s
                                                      select
                                                      local.tee $l30
                                                      i32.store
                                                    end
                                                    local.get $l28
                                                    i32.const -2
                                                    i32.add
                                                    local.set $l28
                                                    local.get $l5
                                                    i32.const 64
                                                    i32.add
                                                    local.set $l5
                                                    local.get $l30
                                                    local.get $l20
                                                    i32.or
                                                    i32.const 0
                                                    i32.ne
                                                    local.get $l25
                                                    i32.or
                                                    local.set $l25
                                                    local.get $l29
                                                    i32.const 2
                                                    i32.add
                                                    local.tee $l29
                                                    i32.const 256
                                                    i32.ne
                                                    br_if $L33
                                                  end
                                                  local.get $l25
                                                  local.get $l26
                                                  i32.const -1
                                                  i32.gt_s
                                                  i32.or
                                                  i32.const 1
                                                  i32.and
                                                  br_if $B30
                                                  local.get $l11
                                                  local.set $l24
                                                  br $B29
                                                end
                                                local.get $l24
                                                i64.const 2
                                                i64.add
                                                local.tee $l22
                                                local.get $l11
                                                i64.le_s
                                                br_if $L27
                                              end
                                            end
                                            local.get $l7
                                            local.get $l24
                                            i64.store offset=32
                                          end
                                          i32.const 0
                                          local.set $l5
                                          local.get $l21
                                          local.get $l11
                                          i64.gt_s
                                          br_if $B18
                                          local.get $l7
                                          i32.const -1
                                          i32.store offset=12
                                          br $B18
                                        end
                                        i32.const 2
                                        i32.const 272099
                                        i32.const 47
                                        call $rm.rm_log
                                        unreachable
                                      end
                                      i32.const 2
                                      i32.const 272099
                                      i32.const 47
                                      call $rm.rm_log
                                      unreachable
                                    end
                                    i32.const 2
                                    i32.const 272099
                                    i32.const 47
                                    call $rm.rm_log
                                    unreachable
                                  end
                                  i32.const 2
                                  i32.const 272099
                                  i32.const 47
                                  call $rm.rm_log
                                  unreachable
                                end
                                i32.const 0
                                local.set $l5
                                local.get $l7
                                i32.load offset=12
                                i32.const 0
                                i32.lt_s
                                br_if $B18
                                local.get $l7
                                i64.load offset=48
                                local.get $l11
                                i64.gt_s
                                br_if $B18
                                local.get $l7
                                i32.const -1
                                i32.store offset=12
                                i32.const -8192
                                local.set $l30
                                loop $L38
                                  i32.const 0
                                  local.set $l5
                                  local.get $l17
                                  local.get $l30
                                  i32.add
                                  local.tee $l20
                                  i32.const 8480
                                  i32.add
                                  i32.const 0
                                  i32.store
                                  local.get $l20
                                  i32.const 8448
                                  i32.add
                                  i32.const 0
                                  i32.store
                                  local.get $l20
                                  i32.const 8416
                                  i32.add
                                  i32.const 0
                                  i32.store
                                  local.get $l20
                                  i32.const 8384
                                  i32.add
                                  i32.const 0
                                  i32.store
                                  local.get $l20
                                  i32.const 8352
                                  i32.add
                                  i32.const 0
                                  i32.store
                                  local.get $l20
                                  i32.const 8320
                                  i32.add
                                  i32.const 0
                                  i32.store
                                  local.get $l20
                                  i32.const 8288
                                  i32.add
                                  i32.const 0
                                  i32.store
                                  local.get $l20
                                  i32.const 8256
                                  i32.add
                                  i32.const 0
                                  i32.store
                                  local.get $l30
                                  i32.const 256
                                  i32.add
                                  local.tee $l30
                                  br_if $L38
                                end
                              end
                              block $B39
                                block $B40
                                  local.get $l6
                                  local.get $p2
                                  i32.ne
                                  br_if $B40
                                  block $B41
                                    local.get $l5
                                    br_if $B41
                                    local.get $l7
                                    local.set $l18
                                    br $B39
                                  end
                                  local.get $l14
                                  local.get $l4
                                  i32.const 12
                                  i32.add
                                  i32.const 4
                                  call $rm.rm_guest_read_bytes
                                  br_if $B10
                                  local.get $l4
                                  i32.load offset=12
                                  local.set $l5
                                  local.get $l13
                                  local.get $l4
                                  i32.const 12
                                  i32.add
                                  i32.const 2
                                  call $rm.rm_guest_read_bytes
                                  br_if $B9
                                  i32.const 0
                                  local.set $l6
                                  local.get $l5
                                  i32.eqz
                                  br_if $B11
                                  local.get $l4
                                  i32.load16_u offset=12
                                  local.tee $l20
                                  i32.const 4096
                                  i32.and
                                  br_if $B11
                                  local.get $l20
                                  i32.const 255
                                  i32.and
                                  i32.const 12
                                  i32.eq
                                  br_if $B11
                                  local.get $l12
                                  local.get $l4
                                  i32.const 12
                                  i32.add
                                  i32.const 1
                                  call $rm.rm_guest_read_bytes
                                  br_if $B8
                                  local.get $l4
                                  i32.load8_u offset=12
                                  local.get $l9
                                  i32.ne
                                  br_if $B11
                                  local.get $l5
                                  i32.const 880
                                  i32.add
                                  local.get $l4
                                  i32.const 12
                                  i32.add
                                  i32.const 4
                                  call $rm.rm_guest_read_bytes
                                  br_if $B7
                                  local.get $l4
                                  i32.load offset=12
                                  i32.const 1
                                  i32.lt_s
                                  br_if $B11
                                  local.get $l7
                                  i32.const 0
                                  i32.const 12352
                                  memory.fill
                                  local.get $l7
                                  local.get $l5
                                  i32.store offset=4
                                  local.get $l7
                                  local.get $p2
                                  i32.store
                                  local.get $l5
                                  i32.const 438
                                  i32.add
                                  call $f67
                                  local.set $l6
                                  local.get $l7
                                  local.get $l11
                                  i64.store offset=40
                                  local.get $l7
                                  i32.const -1
                                  i32.store offset=12
                                  local.get $l7
                                  local.get $l6
                                  i32.store offset=8
                                  local.get $l7
                                  local.get $l11
                                  i64.store offset=32
                                  local.get $l7
                                  i32.const 600
                                  i32.store offset=20
                                  local.get $l7
                                  local.set $l18
                                  br $B39
                                end
                                local.get $l5
                                br_if $B39
                                local.get $l7
                                i32.load offset=12
                                i32.const -1
                                i32.gt_s
                                local.get $l19
                                i32.or
                                local.set $l19
                              end
                              local.get $l17
                              i32.const 12352
                              i32.add
                              local.set $l17
                              local.get $l16
                              i32.const 12352
                              i32.add
                              local.set $l16
                              local.get $p0
                              i32.const 1
                              i32.add
                              local.tee $p0
                              i32.const 10
                              i32.ne
                              br_if $L17
                            end
                            i32.const 0
                            local.set $l6
                            local.get $l18
                            i32.eqz
                            local.get $l19
                            i32.or
                            i32.const 1
                            i32.and
                            br_if $B11
                            block $B42
                              local.get $l18
                              i64.load offset=56
                              local.get $l11
                              i64.eq
                              br_if $B42
                              local.get $l18
                              i32.const 0
                              i32.store offset=24
                              local.get $l18
                              local.get $l11
                              i64.store offset=56
                            end
                            local.get $p1
                            i64.extend_i32_u
                            i64.const 16
                            i64.shl
                            local.get $p1
                            i32.const 52
                            i32.add
                            call $f67
                            i64.extend_i32_u
                            i64.or
                            local.set $l24
                            block $B43
                              local.get $l18
                              i32.load offset=24
                              local.tee $p2
                              i32.const 1
                              i32.lt_s
                              br_if $B43
                              local.get $l18
                              i32.const 8265
                              i32.add
                              local.set $l7
                              local.get $p2
                              local.set $p0
                              block $B44
                                block $B45
                                  loop $L46
                                    local.get $l7
                                    i32.const -9
                                    i32.add
                                    i64.load
                                    local.get $l24
                                    i64.eq
                                    br_if $B45
                                    local.get $l7
                                    i32.const 16
                                    i32.add
                                    local.set $l7
                                    local.get $p0
                                    i32.const -1
                                    i32.add
                                    local.tee $p0
                                    i32.eqz
                                    br_if $B44
                                    br $L46
                                  end
                                end
                                local.get $p3
                                local.get $l7
                                i32.const -1
                                i32.add
                                i32.load8_u
                                i32.ne
                                br_if $B11
                                local.get $l7
                                i32.load8_u
                                local.set $l6
                                br $B11
                              end
                              local.get $p2
                              i32.const 255
                              i32.gt_s
                              br_if $B11
                            end
                            local.get $l18
                            local.get $p2
                            i32.const 1
                            i32.add
                            i32.store offset=24
                            local.get $l18
                            local.get $p2
                            i32.const 4
                            i32.shl
                            i32.add
                            local.tee $l7
                            i32.const 8264
                            i32.add
                            local.get $p3
                            i32.store8
                            local.get $l7
                            i32.const 8256
                            i32.add
                            local.get $l24
                            i64.store
                            local.get $l7
                            i32.const 8265
                            i32.add
                            local.get $l18
                            local.get $p3
                            local.get $l11
                            local.get $l8
                            local.get $p1
                            i32.const 56
                            i32.add
                            call $f95
                            call $f124
                            local.tee $l6
                            i32.store8
                          end
                          local.get $l4
                          i32.const 16
                          i32.add
                          global.set $stack_pointer
                          local.get $l6
                          return
                        end
                        i32.const 2
                        i32.const 272099
                        i32.const 47
                        call $rm.rm_log
                        unreachable
                      end
                      i32.const 2
                      i32.const 272099
                      i32.const 47
                      call $rm.rm_log
                      unreachable
                    end
                    i32.const 2
                    i32.const 272099
                    i32.const 47
                    call $rm.rm_log
                    unreachable
                  end
                  i32.const 2
                  i32.const 272099
                  i32.const 47
                  call $rm.rm_log
                  unreachable
                end
                i32.const 2
                i32.const 272099
                i32.const 47
                call $rm.rm_log
                unreachable
              end
              i32.const 2
              i32.const 272099
              i32.const 47
              call $rm.rm_log
              unreachable
            end
            i32.const 2
            i32.const 272099
            i32.const 47
            call $rm.rm_log
            unreachable
          end
          i32.const 2
          i32.const 272099
          i32.const 47
          call $rm.rm_log
          unreachable
        end
        i32.const 2
        i32.const 272099
        i32.const 47
        call $rm.rm_log
        unreachable
      end
      i32.const 2
      i32.const 272099
      i32.const 47
      call $rm.rm_log
      unreachable
    end
    i32.const 2
    i32.const 272099
    i32.const 47
    call $rm.rm_log
    unreachable)

  (func $f122 (type $t0) (param $p0 i32) (param $p1 i32) (param $p2 i32) (result i32)
    (local $l3 i32)
    (local $l4 i32)
    (local $l5 i32)
    global.get $stack_pointer
    i32.const 16
    i32.sub
    local.tee $l3
    global.set $stack_pointer
    block $B0
      block $B1
        block $B2
          block $B3
            block $B4
              block $B5
                local.get $p2
                i32.const 16
                i32.add
                local.get $l3
                i32.const 2
                i32.add
                i32.const 1
                call $rm.rm_guest_read_bytes
                br_if $B5
                i32.const 0
                local.set $l4
                block $B6
                  local.get $l3
                  i32.load8_u offset=2
                  i32.const 2
                  i32.ne
                  br_if $B6
                  local.get $p2
                  i32.const 110
                  i32.add
                  local.get $l3
                  i32.const 3
                  i32.add
                  i32.const 1
                  call $rm.rm_guest_read_bytes
                  br_if $B4
                  local.get $l3
                  i32.load8_u offset=3
                  br_if $B6
                  local.get $p2
                  i32.const 112
                  i32.add
                  local.get $l3
                  i32.const 4
                  i32.add
                  i32.const 4
                  call $rm.rm_guest_read_bytes
                  br_if $B3
                  local.get $l3
                  i32.load offset=4
                  local.get $p0
                  i32.ne
                  br_if $B6
                  local.get $p2
                  i32.const 48
                  i32.add
                  local.get $l3
                  i32.const 11
                  i32.add
                  i32.const 1
                  call $rm.rm_guest_read_bytes
                  br_if $B2
                  local.get $l3
                  i32.load8_u offset=11
                  i32.const 1
                  i32.and
                  i32.eqz
                  br_if $B6
                  local.get $p2
                  i32.const 56
                  i32.add
                  local.get $l3
                  i32.const 12
                  i32.add
                  i32.const 2
                  call $rm.rm_guest_read_bytes
                  br_if $B1
                  local.get $l3
                  i32.load16_s offset=12
                  i32.const 1
                  i32.lt_s
                  br_if $B6
                  local.get $p2
                  i32.const 82
                  i32.add
                  local.get $l3
                  i32.const 15
                  i32.add
                  i32.const 1
                  call $rm.rm_guest_read_bytes
                  br_if $B0
                  local.get $l3
                  i32.load8_u offset=15
                  i32.const 12
                  i32.ne
                  br_if $B6
                  block $B7
                    i32.const 351
                    call $f89
                    br_if $B7
                    i32.const 352
                    call $f89
                    br_if $B7
                    i32.const 353
                    call $f89
                    br_if $B7
                    i32.const 354
                    call $f89
                    br_if $B7
                    i32.const 355
                    call $f89
                    i32.eqz
                    br_if $B6
                  end
                  local.get $p2
                  i32.const 12
                  i32.add
                  call $f65
                  local.tee $p2
                  i32.eqz
                  br_if $B6
                  local.get $p2
                  i32.const 4972
                  i32.add
                  call $f65
                  local.tee $l5
                  i32.eqz
                  br_if $B6
                  local.get $l5
                  i32.const 12
                  i32.add
                  call $f65
                  local.get $p0
                  i32.ne
                  br_if $B6
                  local.get $l5
                  i32.const 4
                  i32.add
                  call $f65
                  local.set $p0
                  local.get $l5
                  i32.const 8
                  i32.add
                  call $f65
                  local.set $l5
                  block $B8
                    local.get $p1
                    i32.const 253
                    i32.and
                    i32.const 4
                    i32.ne
                    br_if $B8
                    local.get $p0
                    i32.const 42
                    i32.ne
                    br_if $B8
                    local.get $l5
                    i32.const 5
                    i32.gt_u
                    br_if $B8
                    local.get $p2
                    i32.const 5584
                    i32.add
                    call $f66
                    i32.const 1
                    i32.eq
                    local.set $l4
                    br $B6
                  end
                  local.get $p1
                  i32.const 10
                  i32.ne
                  br_if $B6
                  local.get $p0
                  i32.const 52
                  i32.ne
                  br_if $B6
                  local.get $l5
                  i32.const 14
                  i32.gt_u
                  br_if $B6
                  local.get $p2
                  i32.const 5624
                  i32.add
                  call $f65
                  i32.const 1
                  i32.eq
                  local.set $l4
                end
                local.get $l3
                i32.const 16
                i32.add
                global.set $stack_pointer
                local.get $l4
                return
              end
              i32.const 2
              i32.const 272099
              i32.const 47
              call $rm.rm_log
              unreachable
            end
            i32.const 2
            i32.const 272099
            i32.const 47
            call $rm.rm_log
            unreachable
          end
          i32.const 2
          i32.const 272099
          i32.const 47
          call $rm.rm_log
          unreachable
        end
        i32.const 2
        i32.const 272099
        i32.const 47
        call $rm.rm_log
        unreachable
      end
      i32.const 2
      i32.const 272099
      i32.const 47
      call $rm.rm_log
      unreachable
    end
    i32.const 2
    i32.const 272099
    i32.const 47
    call $rm.rm_log
    unreachable)

  (func $f123 (type $t2) (param $p0 i32) (param $p1 i32) (param $p2 i32)
    block $B0
      local.get $p0
      local.get $p1
      local.get $p2
      call $rm.rm_guest_write_bytes
      i32.eqz
      br_if $B0
      i32.const 2
      i32.const 272147
      i32.const 49
      call $rm.rm_log
      unreachable
    end)

  (func $f124 (type $t21) (param $p0 i32) (param $p1 i32) (param $p2 i64) (param $p3 i32) (param $p4 i32) (result i32)
    (local $l5 i32)
    (local $l6 i32)
    (local $l7 i32)
    (local $l8 i64)
    (local $l9 i32)
    i32.const 0
    local.set $l5
    block $B0
      local.get $p0
      i32.load offset=12
      local.tee $l6
      i32.const 0
      i32.lt_s
      br_if $B0
      i32.const 5
      i32.const 0
      local.get $l6
      local.get $p1
      i32.eq
      select
      return
    end
    block $B1
      local.get $p4
      i32.const 1
      i32.lt_s
      br_if $B1
      local.get $p0
      local.get $p1
      i32.const 5
      i32.shl
      i32.add
      i32.const 64
      i32.add
      local.set $l7
      block $B2
        block $B3
          local.get $p3
          i32.load
          local.tee $l6
          i32.eqz
          br_if $B3
          block $B4
            local.get $p2
            local.get $p0
            i64.load offset=40
            i64.ge_s
            br_if $B4
            local.get $p0
            i32.const 0
            i32.store offset=16
            i32.const 0
            return
          end
          local.get $p0
          local.get $p3
          i32.load offset=12
          i32.store offset=16
          block $B5
            block $B6
              local.get $l7
              i32.load offset=8
              local.tee $p4
              i32.eqz
              br_if $B6
              local.get $p2
              local.get $l7
              i64.load offset=16
              local.tee $l8
              i64.sub
              i64.const 60
              i64.lt_s
              br_if $B5
            end
            local.get $l7
            local.get $p2
            i64.store offset=16
            local.get $l7
            local.get $l7
            i32.load
            i32.store offset=4
            i32.const 0
            local.set $p4
            local.get $p2
            local.set $l8
          end
          local.get $l7
          local.get $p4
          local.get $l6
          i32.add
          local.tee $p4
          i32.store offset=8
          block $B7
            block $B8
              local.get $p4
              i32.const 1200
              i32.lt_s
              br_if $B8
              local.get $p0
              local.get $l8
              i64.const 60
              i64.add
              i64.store offset=40
              local.get $l7
              i32.load offset=4
              i32.const 1200
              i32.add
              local.set $l6
              br $B7
            end
            local.get $l7
            i32.load
            local.get $l6
            i32.add
            local.set $l6
          end
          local.get $l7
          local.get $l6
          i32.store
          local.get $p0
          i32.const 96
          i32.add
          local.set $l6
          local.get $p1
          local.set $p4
          i32.const 0
          local.set $l5
          loop $L9
            block $B10
              local.get $p4
              i32.eqz
              br_if $B10
              local.get $l6
              i32.const -32
              i32.add
              local.tee $l9
              local.get $l9
              i32.load
              local.get $p3
              i32.load offset=4
              i32.sub
              local.tee $l9
              i32.const 0
              local.get $l9
              i32.const 0
              i32.gt_s
              select
              i32.store
            end
            block $B11
              local.get $l5
              i32.const 1
              i32.or
              local.get $p1
              i32.eq
              br_if $B11
              local.get $l6
              local.get $l6
              i32.load
              local.get $p3
              i32.load offset=4
              i32.sub
              local.tee $l9
              i32.const 0
              local.get $l9
              i32.const 0
              i32.gt_s
              select
              i32.store
            end
            local.get $p4
            i32.const -2
            i32.add
            local.set $p4
            local.get $l6
            i32.const 64
            i32.add
            local.set $l6
            local.get $l5
            i32.const 2
            i32.add
            local.tee $l5
            i32.const 256
            i32.ne
            br_if $L9
          end
          i32.const 0
          local.set $l5
          local.get $l7
          i32.load
          i32.const 5000
          i32.lt_s
          br_if $B1
          local.get $p0
          i64.const 2576980377600
          i64.store offset=16
          local.get $l7
          i32.const 5000
          i32.store
          br $B2
        end
        local.get $l7
        local.get $l7
        i32.load
        local.get $p4
        i32.add
        local.tee $l6
        i32.store
        local.get $l6
        i32.const 180
        i32.const 300
        local.get $l7
        i32.load8_u offset=24
        select
        i32.lt_s
        br_if $B1
        local.get $l7
        i32.const 1
        i32.store8 offset=24
      end
      local.get $p0
      local.get $p1
      i32.store offset=12
      local.get $p0
      local.get $p2
      local.get $p3
      i32.load offset=16
      i32.const 60
      i32.mul
      i64.extend_i32_s
      i64.add
      i64.store offset=48
      i32.const 0
      local.set $l5
    end
    local.get $l5)
