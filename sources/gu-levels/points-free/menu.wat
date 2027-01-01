;; 点数制-允许免素材 · 工房与装备界面
  (func $cursor_move (type $t15) (param $p0 i32)
    (local $l1 i32)
    (local $l2 i32)
    (local $l3 i32)
    (local $l4 i32)
    (local $l5 i32)
    global.get $stack_pointer
    i32.const 32
    i32.sub
    local.tee $l1
    global.set $stack_pointer
    block $B0
      block $B1
        block $B2
          block $B3
            i32.const 0
            i32.load8_u offset=1003320
            i32.eqz
            br_if $B3
            local.get $p0
            i32.const 0
            call $rm.rm_call_arg
            i32.const 0
            i32.load offset=1003260
            i32.eq
            br_if $B2
          end
          local.get $p0
          call $rm.rm_call_next
          i32.eqz
          br_if $B1
          i32.const 2
          i32.const 272197
          i32.const 31
          call $rm.rm_log
          unreachable
        end
        local.get $l1
        i32.const 12
        i32.add
        call $f204
        local.get $p0
        i32.const 1
        call $rm.rm_call_arg
        local.set $l2
        block $B4
          block $B5
            block $B6
              block $B7
                block $B8
                  local.get $p0
                  i32.const 0
                  i32.const 0
                  i32.load offset=1003324
                  call $rm.rm_call_set_arg
                  br_if $B8
                  local.get $p0
                  call $rm.rm_call_next
                  br_if $B7
                  i32.const 0
                  i32.load offset=1003324
                  i32.const 13
                  i32.add
                  local.get $l1
                  i32.const 31
                  i32.add
                  i32.const 1
                  call $rm.rm_guest_read_bytes
                  br_if $B6
                  local.get $l1
                  i32.load offset=20
                  local.get $l1
                  i32.load8_u offset=31
                  local.tee $p0
                  i32.le_s
                  br_if $B1
                  block $B9
                    i32.const 0
                    i32.load8_u offset=1003301
                    i32.const 1
                    i32.ne
                    br_if $B9
                    local.get $l1
                    i32.load offset=12
                    local.tee $l3
                    local.get $p0
                    i32.add
                    local.set $l4
                    block $B10
                      local.get $l2
                      i32.const 160
                      i32.and
                      i32.eqz
                      br_if $B10
                      local.get $l1
                      i32.load offset=24
                      local.tee $l5
                      i32.const 7
                      i32.lt_s
                      br_if $B10
                      local.get $l5
                      i32.const -1
                      i32.add
                      local.tee $l4
                      local.get $l3
                      i32.const 6
                      i32.div_s
                      i32.const 1
                      i32.const -1
                      local.get $l2
                      i32.const 32
                      i32.and
                      select
                      i32.add
                      local.get $l5
                      i32.const 5
                      i32.add
                      i32.const 6
                      i32.div_u
                      local.tee $l2
                      i32.add
                      local.get $l2
                      i32.rem_s
                      i32.const 6
                      i32.mul
                      local.get $p0
                      i32.add
                      local.tee $p0
                      local.get $l4
                      local.get $p0
                      i32.lt_s
                      select
                      local.set $l4
                    end
                    block $B11
                      local.get $l4
                      local.get $l1
                      i32.load offset=16
                      local.get $l3
                      i32.add
                      i32.eq
                      br_if $B11
                      i32.const 0
                      i32.const 0
                      i32.store8 offset=1003328
                      i32.const 0
                      i32.const 0
                      i32.store offset=1003304
                    end
                    block $B12
                      i32.const 0
                      i32.load8_u offset=1003300
                      i32.const 1
                      i32.ne
                      br_if $B12
                      i32.const 0
                      local.get $l4
                      i32.store offset=1003488
                      br $B1
                    end
                    i32.const 0
                    local.get $l4
                    i32.store offset=1003492
                    br $B1
                  end
                  block $B13
                    i32.const 0
                    i32.load8_u offset=1003303
                    i32.const 1
                    i32.ne
                    br_if $B13
                    block $B14
                      block $B15
                        block $B16
                          local.get $l1
                          i32.load offset=16
                          local.tee $l4
                          i32.const 1
                          i32.add
                          i32.const 7
                          i32.rem_s
                          local.get $p0
                          i32.ne
                          br_if $B16
                          i32.const 0
                          i32.load offset=1003272
                          i32.const 1
                          i32.add
                          i32.const 8
                          i32.rem_s
                          local.set $l2
                          br $B15
                        end
                        block $B17
                          local.get $l4
                          i32.const 6
                          i32.add
                          i32.const 7
                          i32.rem_s
                          local.get $p0
                          i32.ne
                          br_if $B17
                          i32.const 0
                          i32.load offset=1003272
                          i32.const 7
                          i32.add
                          i32.const 8
                          i32.rem_s
                          local.set $l2
                          br $B15
                        end
                        i32.const 0
                        i32.load offset=1003272
                        local.set $l2
                        local.get $l4
                        local.get $p0
                        i32.eq
                        br_if $B14
                        local.get $p0
                        i32.const 1
                        i32.gt_u
                        local.get $l2
                        i32.const 5
                        i32.gt_s
                        i32.and
                        local.get $p0
                        i32.add
                        local.set $l2
                      end
                      i32.const 0
                      local.get $l2
                      i32.store offset=1003272
                    end
                    i32.const 0
                    i32.load offset=1003260
                    local.set $p0
                    local.get $l1
                    i32.const 0
                    local.get $l2
                    local.get $l2
                    i32.const 7
                    i32.eq
                    select
                    i32.store8 offset=31
                    local.get $p0
                    i32.const 13
                    i32.add
                    local.get $l1
                    i32.const 31
                    i32.add
                    i32.const 1
                    call $rm.rm_guest_write_bytes
                    i32.eqz
                    br_if $B1
                    i32.const 2
                    i32.const 272147
                    i32.const 49
                    call $rm.rm_log
                    unreachable
                  end
                  block $B18
                    i32.const 0
                    i32.load8_u offset=1003300
                    local.tee $l4
                    br_if $B18
                    local.get $l2
                    i32.const 80
                    i32.and
                    i32.eqz
                    br_if $B18
                    local.get $l1
                    i32.load offset=16
                    local.set $l2
                    block $B19
                      block $B20
                        block $B21
                          local.get $p0
                          br_if $B21
                          local.get $l2
                          i32.const 5
                          i32.eq
                          br_if $B20
                        end
                        block $B22
                          local.get $p0
                          i32.const 5
                          i32.ne
                          br_if $B22
                          local.get $l2
                          i32.eqz
                          br_if $B20
                        end
                        i32.const 0
                        i32.load offset=1003276
                        local.set $l2
                        br $B19
                      end
                      i32.const 0
                      i32.const 1
                      i32.const 0
                      i32.load offset=1003276
                      local.tee $p0
                      i32.sub
                      local.tee $l2
                      i32.store offset=1003276
                      i32.const 0
                      i32.const 5
                      local.get $p0
                      i32.const 1
                      i32.eq
                      select
                      local.set $p0
                    end
                    i32.const 0
                    local.get $l2
                    local.get $p0
                    i32.add
                    local.tee $p0
                    i32.store offset=1003272
                    i32.const 0
                    i32.load offset=1003260
                    i32.const 13
                    i32.add
                    local.set $l2
                    br $B5
                  end
                  i32.const 0
                  i32.const 0
                  i32.load offset=1003276
                  local.get $p0
                  i32.add
                  local.tee $p0
                  i32.store offset=1003272
                  i32.const 0
                  i32.load offset=1003260
                  i32.const 13
                  i32.add
                  local.set $l2
                  local.get $l4
                  i32.eqz
                  br_if $B5
                  local.get $p0
                  i32.const 3
                  local.get $p0
                  i32.const 3
                  i32.lt_s
                  select
                  local.set $p0
                  br $B4
                end
                i32.const 2
                i32.const 271942
                i32.const 38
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
          local.get $p0
          local.get $p0
          i32.const 3
          i32.gt_s
          i32.sub
          local.set $p0
        end
        local.get $l1
        local.get $p0
        i32.store8 offset=31
        local.get $l2
        local.get $l1
        i32.const 31
        i32.add
        i32.const 1
        call $rm.rm_guest_write_bytes
        br_if $B0
      end
      local.get $l1
      i32.const 32
      i32.add
      global.set $stack_pointer
      return
    end
    i32.const 2
    i32.const 272147
    i32.const 49
    call $rm.rm_log
    unreachable)

  (func $f204 (type $t15) (param $p0 i32)
    (local $l1 i32)
    (local $l2 i32)
    (local $l3 i32)
    (local $l4 i32)
    (local $l5 i32)
    global.get $stack_pointer
    i32.const 80
    i32.sub
    local.tee $l1
    global.set $stack_pointer
    i32.const 0
    i32.load8_u offset=1003301
    local.set $l2
    block $B0
      block $B1
        i32.const 0
        i32.load8_u offset=1003303
        i32.const 1
        i32.ne
        br_if $B1
        local.get $l2
        i32.const 1
        i32.and
        br_if $B1
        i32.const 0
        local.set $l3
        local.get $p0
        i32.const 0
        i32.store
        i32.const 7
        local.set $l2
        local.get $p0
        i32.const 7
        i32.store offset=8
        local.get $p0
        i32.const 0
        i32.load offset=1003272
        local.tee $l4
        local.get $l4
        i32.const 5
        i32.gt_s
        i32.sub
        local.tee $l4
        i32.store offset=4
        br $B0
      end
      block $B2
        block $B3
          local.get $l2
          i32.const 1
          i32.and
          i32.eqz
          br_if $B3
          block $B4
            block $B5
              i32.const 0
              i32.load8_u offset=1003300
              local.tee $l5
              i32.const 1
              i32.ne
              br_if $B5
              i32.const 17
              local.set $l3
              i32.const 0
              i32.load8_u offset=1003302
              i32.const 1
              i32.ne
              br_if $B4
              i32.const 0
              local.set $l3
              i32.const 0
              i32.load offset=1003284
              i32.const 2
              i32.shl
              i32.const 309968
              i32.add
              i32.load
              local.set $l4
              i32.const -10560
              local.set $l2
              loop $L6
                local.get $l3
                local.get $l2
                i32.const 309940
                i32.add
                i32.load
                local.get $l4
                i32.eq
                i32.add
                local.get $l2
                i32.const 310180
                i32.add
                i32.load
                local.get $l4
                i32.eq
                i32.add
                local.get $l2
                i32.const 310420
                i32.add
                i32.load
                local.get $l4
                i32.eq
                i32.add
                local.get $l2
                i32.const 310660
                i32.add
                i32.load
                local.get $l4
                i32.eq
                i32.add
                local.set $l3
                local.get $l2
                i32.const 960
                i32.add
                local.tee $l2
                br_if $L6
                br $B4
              end
            end
            i32.const 0
            i32.load offset=3233928
            local.tee $l2
            i32.const 1
            local.get $l2
            i32.const 1
            i32.gt_s
            select
            local.set $l3
          end
          local.get $p0
          i32.const 1003488
          i32.const 1003492
          local.get $l5
          i32.const 1
          i32.and
          select
          i32.load
          local.tee $l2
          i32.const 6
          i32.rem_s
          local.tee $l4
          i32.store offset=4
          local.get $p0
          local.get $l2
          local.get $l4
          i32.sub
          local.tee $l2
          i32.store
          local.get $l3
          local.get $l2
          i32.sub
          local.tee $l2
          i32.const 6
          local.get $l2
          i32.const 6
          i32.lt_s
          select
          local.set $l2
          br $B2
        end
        i32.const 0
        local.set $l3
        local.get $p0
        i32.const 0
        i32.store
        local.get $p0
        i32.const 0
        i32.load offset=1003272
        i32.const 0
        i32.load offset=1003276
        i32.sub
        local.tee $l4
        i32.store offset=4
        i32.const 5
        i32.const 6
        i32.const 0
        i32.load8_u offset=1003300
        select
        local.set $l2
      end
      local.get $p0
      local.get $l2
      i32.store offset=8
    end
    local.get $p0
    local.get $l3
    i32.store offset=12
    block $B7
      block $B8
        block $B9
          block $B10
            i32.const 0
            i32.load offset=1003260
            local.get $l1
            i32.const 16
            i32.add
            i32.const 36
            call $rm.rm_guest_read_bytes
            br_if $B10
            i32.const 0
            i32.load offset=1003324
            local.get $l1
            i32.const 16
            i32.add
            i32.const 36
            call $rm.rm_guest_write_bytes
            br_if $B9
            local.get $l1
            i64.const 1
            i64.store offset=8 align=4
            local.get $l1
            local.get $l2
            i32.store offset=4
            local.get $l1
            i32.const 0
            i32.load offset=1003324
            i32.store
            i32.const 0
            i32.load offset=342204
            i32.const 5565932
            i32.add
            local.get $l1
            i32.const 4
            i32.const 0
            i32.const 0
            i32.const 0
            i32.const 0
            local.get $l1
            i32.const 60
            i32.add
            local.get $l1
            i32.const 76
            i32.add
            local.get $l1
            i32.const 64
            i32.add
            call $rm.rm_guest_call_fp
            i32.const 1
            i32.ne
            br_if $B8
            i32.const 0
            i32.load offset=1003324
            local.set $l2
            local.get $l1
            local.get $l4
            i32.store8 offset=64
            local.get $l2
            i32.const 13
            i32.add
            local.get $l1
            i32.const 64
            i32.add
            i32.const 1
            call $rm.rm_guest_write_bytes
            br_if $B7
            local.get $l1
            i32.const 80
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
      i32.const 272055
      i32.const 43
      call $rm.rm_log
      unreachable
    end
    i32.const 2
    i32.const 272147
    i32.const 49
    call $rm.rm_log
    unreachable)

  (func $draw_material (type $t15) (param $p0 i32)
    (local $l1 i32)
    (local $l2 i32)
    (local $l3 i32)
    (local $l4 i32)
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
                  i32.const 0
                  i32.load offset=1003256
                  local.tee $l3
                  i32.eqz
                  br_if $B6
                  local.get $l2
                  i32.const 0
                  i32.load offset=1003268
                  i32.ne
                  br_if $B6
                  local.get $l2
                  i32.const 76
                  i32.add
                  local.tee $l2
                  local.get $l1
                  i32.const 4
                  i32.add
                  i32.const 4
                  call $rm.rm_guest_read_bytes
                  br_if $B3
                  local.get $l1
                  i32.load offset=4
                  local.tee $l4
                  local.get $l3
                  i32.const 11808
                  i32.add
                  i32.ne
                  br_if $B6
                  local.get $l3
                  call $f206
                  br_if $B5
                end
                local.get $p0
                call $rm.rm_call_next
                i32.eqz
                br_if $B4
                i32.const 2
                i32.const 272197
                i32.const 31
                call $rm.rm_log
                unreachable
              end
              local.get $l1
              i32.const 0
              i32.load offset=1003496
              i32.store offset=8
              local.get $l2
              local.get $l1
              i32.const 8
              i32.add
              i32.const 4
              call $rm.rm_guest_write_bytes
              br_if $B2
              local.get $p0
              call $rm.rm_call_next
              local.set $p0
              local.get $l1
              local.get $l4
              i32.store offset=12
              local.get $l2
              local.get $l1
              i32.const 12
              i32.add
              i32.const 4
              call $rm.rm_guest_write_bytes
              br_if $B1
              local.get $p0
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
    unreachable)

  (func $f206 (type $t3) (param $p0 i32) (result i32)
    (local $l1 i32)
    (local $l2 i32)
    global.get $stack_pointer
    i32.const 16
    i32.sub
    local.tee $l1
    global.set $stack_pointer
    block $B0
      block $B1
        block $B2
          block $B3
            local.get $p0
            i32.const 4
            i32.add
            local.get $l1
            i32.const 10
            i32.add
            i32.const 1
            call $rm.rm_guest_read_bytes
            br_if $B3
            i32.const 0
            local.set $l2
            block $B4
              local.get $l1
              i32.load8_u offset=10
              i32.const 1
              i32.ne
              br_if $B4
              local.get $p0
              i32.const 8050
              i32.add
              local.get $l1
              i32.const 11
              i32.add
              i32.const 1
              call $rm.rm_guest_read_bytes
              br_if $B2
              local.get $l1
              i32.load8_u offset=11
              i32.const 4
              i32.ne
              br_if $B4
              local.get $p0
              i32.const 11540
              i32.add
              local.get $l1
              i32.const 12
              i32.add
              i32.const 2
              call $rm.rm_guest_read_bytes
              br_if $B1
              local.get $l1
              i32.load16_u offset=12
              i32.const 7
              i32.ne
              br_if $B4
              local.get $p0
              i32.const 11542
              i32.add
              local.get $l1
              i32.const 14
              i32.add
              i32.const 2
              call $rm.rm_guest_read_bytes
              br_if $B0
              local.get $l1
              i32.load16_u offset=14
              i32.eqz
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

  (func $smith_ctrl (type $t15) (param $p0 i32)
    local.get $p0
    i32.const 1
    call $f208)

  (func $f208 (type $t17) (param $p0 i32) (param $p1 i32)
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
    global.get $stack_pointer
    i32.const 112
    i32.sub
    local.tee $l2
    global.set $stack_pointer
    i32.const 0
    local.set $l3
    local.get $p0
    i32.const 0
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
                                    block $B16
                                      block $B17
                                        block $B18
                                          block $B19
                                            block $B20
                                              block $B21
                                                block $B22
                                                  block $B23
                                                    block $B24
                                                      local.get $p1
                                                      i32.eqz
                                                      br_if $B24
                                                      i32.const 0
                                                      local.set $l5
                                                      local.get $l4
                                                      call $f206
                                                      i32.eqz
                                                      br_if $B23
                                                      br $B21
                                                    end
                                                    local.get $l4
                                                    call $f209
                                                    br_if $B22
                                                  end
                                                  block $B25
                                                    i32.const 0
                                                    i32.load offset=1003256
                                                    local.get $l4
                                                    i32.ne
                                                    br_if $B25
                                                    call $f210
                                                    i32.const 0
                                                    i32.const 0
                                                    i32.store offset=1003256
                                                  end
                                                  local.get $p0
                                                  call $rm.rm_call_next
                                                  i32.eqz
                                                  br_if $B0
                                                  i32.const 2
                                                  i32.const 272197
                                                  i32.const 31
                                                  call $rm.rm_log
                                                  unreachable
                                                end
                                                local.get $l4
                                                i32.const 350
                                                i32.add
                                                local.get $l2
                                                i32.const 48
                                                i32.add
                                                i32.const 1
                                                call $rm.rm_guest_read_bytes
                                                br_if $B20
                                                local.get $l2
                                                i32.load8_u offset=48
                                                local.tee $l6
                                                i32.const 7
                                                i32.eq
                                                local.set $l3
                                                local.get $l6
                                                i32.const 7
                                                i32.ne
                                                local.set $l5
                                                i32.const 0
                                                i32.load offset=1003256
                                                local.get $l4
                                                i32.ne
                                                br_if $B21
                                                i32.const 0
                                                i32.load8_u offset=1003303
                                                i32.const 255
                                                i32.and
                                                local.get $l3
                                                i32.ne
                                                br_if $B21
                                                block $B26
                                                  block $B27
                                                    local.get $l6
                                                    i32.const 7
                                                    i32.ne
                                                    br_if $B27
                                                    i32.const 0
                                                    i32.const 0
                                                    i32.load offset=1003272
                                                    local.tee $l6
                                                    local.get $l6
                                                    i32.const 7
                                                    i32.eq
                                                    select
                                                    local.set $l6
                                                    br $B26
                                                  end
                                                  local.get $l4
                                                  i32.const 132
                                                  i32.add
                                                  local.get $l2
                                                  i32.const 48
                                                  i32.add
                                                  i32.const 4
                                                  call $rm.rm_guest_read_bytes
                                                  br_if $B19
                                                  local.get $l2
                                                  i32.load offset=48
                                                  local.set $l6
                                                end
                                                local.get $l2
                                                local.get $l6
                                                i32.store8 offset=48
                                                local.get $l4
                                                i32.const 349
                                                i32.add
                                                local.get $l2
                                                i32.const 48
                                                i32.add
                                                i32.const 1
                                                call $rm.rm_guest_write_bytes
                                                br_if $B18
                                              end
                                              i32.const 0
                                              i32.load offset=342204
                                              i32.const 25740912
                                              i32.add
                                              local.get $l2
                                              i32.const 48
                                              i32.add
                                              i32.const 4
                                              call $rm.rm_guest_read_bytes
                                              br_if $B17
                                              local.get $l2
                                              i32.load offset=48
                                              local.set $l7
                                              i32.const 0
                                              i32.load offset=342204
                                              i32.const 25741896
                                              i32.add
                                              local.get $l2
                                              i32.const 48
                                              i32.add
                                              i32.const 4
                                              call $rm.rm_guest_read_bytes
                                              br_if $B16
                                              i32.const 0
                                              local.set $l6
                                              block $B28
                                                i32.const 0
                                                i32.load8_u offset=998564
                                                i32.eqz
                                                br_if $B28
                                                local.get $l2
                                                i32.load offset=48
                                                local.tee $l8
                                                i32.eqz
                                                br_if $B28
                                                local.get $l8
                                                i32.const 28
                                                i32.add
                                                local.get $l2
                                                i32.const 48
                                                i32.add
                                                i32.const 4
                                                call $rm.rm_guest_read_bytes
                                                br_if $B15
                                                local.get $l2
                                                i32.load offset=48
                                                i32.const 2
                                                i32.ne
                                                br_if $B28
                                                local.get $l2
                                                i32.const 64
                                                i32.add
                                                call $f42
                                                local.get $l2
                                                local.get $l2
                                                i32.load offset=72
                                                i32.store offset=40
                                                local.get $l2
                                                local.get $l2
                                                i64.load offset=64 align=4
                                                i64.store offset=32
                                                local.get $l2
                                                i32.const 32
                                                i32.add
                                                call $f171
                                                local.set $l6
                                              end
                                              block $B29
                                                local.get $p1
                                                i32.const 2
                                                i32.shl
                                                local.tee $l8
                                                i32.load offset=3234036
                                                local.get $l6
                                                i32.const 1
                                                i32.add
                                                local.tee $l9
                                                i32.eq
                                                br_if $B29
                                                local.get $l8
                                                i32.const 3234036
                                                i32.add
                                                local.get $l9
                                                i32.store
                                                local.get $l2
                                                i32.const 269573
                                                i32.const 268534
                                                local.get $p1
                                                select
                                                i32.store offset=16
                                                local.get $l2
                                                i32.const 0
                                                i32.load8_u offset=998564
                                                i32.store offset=20
                                                local.get $l2
                                                local.get $l6
                                                i32.const 65535
                                                i32.and
                                                i32.store offset=28
                                                local.get $l2
                                                local.get $l6
                                                i32.const 16
                                                i32.shr_u
                                                i32.const -1
                                                i32.add
                                                i32.store offset=24
                                                i32.const 272525
                                                local.get $l2
                                                i32.const 16
                                                i32.add
                                                call $f52
                                              end
                                              i32.const 0
                                              local.set $l9
                                              i32.const 0
                                              i32.load offset=1003256
                                              local.set $l8
                                              block $B30
                                                block $B31
                                                  local.get $l6
                                                  i32.eqz
                                                  br_if $B31
                                                  local.get $l7
                                                  i32.eqz
                                                  br_if $B31
                                                  local.get $l8
                                                  i32.eqz
                                                  br_if $B30
                                                  i32.const 0
                                                  i32.load offset=1003264
                                                  local.get $l6
                                                  i32.eq
                                                  br_if $B30
                                                  br $B2
                                                end
                                                local.get $l8
                                                br_if $B2
                                                i32.const 0
                                                local.set $p1
                                                br $B1
                                              end
                                              block $B32
                                                block $B33
                                                  local.get $l8
                                                  local.get $l4
                                                  i32.ne
                                                  br_if $B33
                                                  i32.const 0
                                                  i32.load8_u offset=1003300
                                                  i32.const 255
                                                  i32.and
                                                  local.get $p1
                                                  i32.ne
                                                  br_if $B33
                                                  i32.const 0
                                                  i32.load8_u offset=1003303
                                                  i32.const 255
                                                  i32.and
                                                  local.get $l3
                                                  i32.eq
                                                  br_if $B32
                                                end
                                                local.get $l4
                                                i32.const 8036
                                                i32.const 336
                                                local.get $p1
                                                select
                                                i32.add
                                                local.tee $l9
                                                i32.const 13
                                                i32.add
                                                local.get $l2
                                                i32.const 48
                                                i32.add
                                                i32.const 1
                                                call $rm.rm_guest_read_bytes
                                                br_if $B14
                                                block $B34
                                                  local.get $l3
                                                  local.get $l2
                                                  i32.load8_u offset=48
                                                  local.tee $l8
                                                  i32.const 6
                                                  i32.gt_u
                                                  i32.and
                                                  i32.const 1
                                                  i32.ne
                                                  br_if $B34
                                                  local.get $p0
                                                  call $rm.rm_call_next
                                                  i32.eqz
                                                  br_if $B0
                                                  i32.const 2
                                                  i32.const 272197
                                                  i32.const 31
                                                  call $rm.rm_log
                                                  unreachable
                                                end
                                                i32.const 0
                                                i64.const 0
                                                i64.store offset=1003304 align=4
                                                i32.const 0
                                                local.get $l3
                                                i32.store8 offset=1003303
                                                i32.const 0
                                                local.get $p1
                                                i32.store8 offset=1003300
                                                i32.const 0
                                                i64.const 0
                                                i64.store offset=1003288 align=4
                                                i32.const 0
                                                i64.const 0
                                                i64.store offset=1003280 align=4
                                                i32.const 0
                                                local.get $l6
                                                i32.store offset=1003264
                                                i32.const 0
                                                local.get $l9
                                                i32.store offset=1003260
                                                i32.const 0
                                                local.get $l4
                                                i32.store offset=1003256
                                                i32.const 0
                                                i64.const 0
                                                i64.store offset=1003312 align=4
                                                i32.const 0
                                                local.get $l5
                                                local.get $l8
                                                i32.const 255
                                                i32.and
                                                i32.const 2
                                                i32.gt_u
                                                i32.and
                                                local.get $l8
                                                i32.add
                                                local.tee $l6
                                                i32.store offset=1003272
                                                i32.const 0
                                                local.get $l3
                                                i32.const -1
                                                i32.xor
                                                local.get $l6
                                                i32.const 6
                                                i32.eq
                                                i32.and
                                                i32.store offset=1003276
                                                i32.const 0
                                                i32.const 0
                                                i32.store16 offset=1003301 align=1
                                                i32.const 0
                                                i32.const 0
                                                i32.store offset=1003296
                                                i32.const 0
                                                i32.const 0
                                                i32.store offset=1003268
                                              end
                                              i32.const 0
                                              i32.load offset=342204
                                              i32.const 6674920
                                              i32.add
                                              local.get $l2
                                              i32.const 108
                                              i32.add
                                              i32.const 0
                                              i32.const 0
                                              i32.const 0
                                              i32.const 0
                                              i32.const 0
                                              local.get $l2
                                              i32.const 84
                                              i32.add
                                              local.get $l2
                                              i32.const 92
                                              i32.add
                                              local.get $l2
                                              i32.const 48
                                              i32.add
                                              call $rm.rm_guest_call_fp
                                              i32.const 1
                                              i32.ne
                                              br_if $B13
                                              block $B35
                                                local.get $l2
                                                i32.load offset=84
                                                i32.eqz
                                                br_if $B35
                                                local.get $p0
                                                call $rm.rm_call_next
                                                i32.eqz
                                                br_if $B0
                                                i32.const 2
                                                i32.const 272197
                                                i32.const 31
                                                call $rm.rm_log
                                                unreachable
                                              end
                                              local.get $l7
                                              i32.const 27644
                                              i32.add
                                              local.get $l2
                                              i32.const 48
                                              i32.add
                                              i32.const 4
                                              call $rm.rm_guest_read_bytes
                                              br_if $B12
                                              local.get $l2
                                              i32.load offset=48
                                              local.tee $l6
                                              i32.const 16384
                                              i32.and
                                              local.set $l3
                                              local.get $l6
                                              i32.const 8192
                                              i32.and
                                              local.set $l8
                                              block $B36
                                                i32.const 0
                                                i32.load8_u offset=1003301
                                                br_if $B36
                                                block $B37
                                                  local.get $l3
                                                  i32.eqz
                                                  br_if $B37
                                                  local.get $l8
                                                  i32.const 13
                                                  i32.shr_u
                                                  local.set $l6
                                                  br $B6
                                                end
                                                local.get $l8
                                                i32.const 0
                                                i32.ne
                                                local.get $l6
                                                i32.const 80
                                                i32.and
                                                i32.const 0
                                                i32.ne
                                                i32.const 0
                                                i32.load8_u offset=1003303
                                                local.tee $l9
                                                i32.and
                                                local.tee $l3
                                                i32.and
                                                local.set $l6
                                                local.get $l3
                                                br_if $B6
                                                local.get $l8
                                                i32.eqz
                                                br_if $B6
                                                i32.const 0
                                                i32.load offset=1003272
                                                i32.const 4
                                                i32.const 7
                                                i32.const 3
                                                local.get $l9
                                                i32.const 1
                                                i32.and
                                                select
                                                i32.const 0
                                                i32.load8_u offset=1003300
                                                local.tee $l6
                                                select
                                                i32.ne
                                                br_if $B5
                                                block $B38
                                                  block $B39
                                                    local.get $l6
                                                    i32.eqz
                                                    br_if $B39
                                                    i32.const 0
                                                    local.set $l6
                                                    i32.const 0
                                                    i32.load offset=342204
                                                    i32.const 34761112
                                                    i32.add
                                                    local.get $l2
                                                    i32.const 48
                                                    i32.add
                                                    i32.const 4
                                                    call $rm.rm_guest_read_bytes
                                                    br_if $B11
                                                    block $B40
                                                      local.get $l2
                                                      i32.load offset=48
                                                      local.tee $l3
                                                      i32.eqz
                                                      br_if $B40
                                                      local.get $l3
                                                      local.get $l2
                                                      i32.const 48
                                                      i32.add
                                                      i32.const 4
                                                      call $rm.rm_guest_read_bytes
                                                      br_if $B10
                                                      i32.const 0
                                                      local.set $l6
                                                      local.get $l2
                                                      i32.load offset=48
                                                      i32.const 0
                                                      i32.load offset=342204
                                                      i32.const 24463960
                                                      i32.add
                                                      i32.ne
                                                      br_if $B40
                                                      local.get $l3
                                                      i32.const 4504256
                                                      i32.add
                                                      local.get $l2
                                                      i32.const 48
                                                      i32.add
                                                      i32.const 4
                                                      call $rm.rm_guest_read_bytes
                                                      br_if $B9
                                                      local.get $l2
                                                      i32.load offset=48
                                                      local.set $l9
                                                      local.get $l3
                                                      i32.const 4504260
                                                      i32.add
                                                      local.get $l2
                                                      i32.const 48
                                                      i32.add
                                                      i32.const 4
                                                      call $rm.rm_guest_read_bytes
                                                      br_if $B8
                                                      local.get $l2
                                                      i32.load offset=48
                                                      local.set $l8
                                                      local.get $l3
                                                      i32.const 4504264
                                                      i32.add
                                                      local.get $l2
                                                      i32.const 48
                                                      i32.add
                                                      i32.const 4
                                                      call $rm.rm_guest_read_bytes
                                                      br_if $B7
                                                      local.get $l8
                                                      i32.eqz
                                                      br_if $B40
                                                      local.get $l9
                                                      i32.const 16384
                                                      i32.gt_u
                                                      br_if $B40
                                                      local.get $l2
                                                      i32.load offset=48
                                                      local.tee $l3
                                                      i32.const 1280
                                                      i32.lt_u
                                                      br_if $B40
                                                      local.get $l9
                                                      i32.const 720
                                                      i32.mul
                                                      local.get $l8
                                                      i32.div_u
                                                      local.tee $l8
                                                      local.get $l3
                                                      i32.le_u
                                                      br_if $B40
                                                      i32.const -41
                                                      local.get $l8
                                                      local.get $l3
                                                      i32.sub
                                                      local.tee $l6
                                                      i32.const 10
                                                      i32.div_u
                                                      local.get $l6
                                                      i32.const 239
                                                      i32.gt_u
                                                      select
                                                      local.set $l6
                                                    end
                                                    i32.const 0
                                                    local.get $l6
                                                    i32.store offset=1003280
                                                    i32.const 0
                                                    i32.const 0
                                                    i32.store offset=1003488
                                                    i32.const 0
                                                    i32.const 267281
                                                    i32.const 13
                                                    call $rm.rm_log
                                                    br $B38
                                                  end
                                                  i32.const 0
                                                  i32.const 0
                                                  i32.store offset=3233928
                                                  i32.const -1
                                                  local.set $l6
                                                  i32.const 0
                                                  i32.load16_u offset=1003266
                                                  i32.const -1
                                                  i32.add
                                                  local.set $l7
                                                  i32.const 0
                                                  local.set $l3
                                                  block $B41
                                                    i32.const 0
                                                    i32.load offset=998568
                                                    local.tee $l10
                                                    i32.const 1
                                                    i32.lt_s
                                                    br_if $B41
                                                    i32.const 0
                                                    local.set $l8
                                                    i32.const 0
                                                    local.set $l3
                                                    block $B42
                                                      block $B43
                                                        local.get $l10
                                                        i32.const 1
                                                        i32.eq
                                                        br_if $B43
                                                        local.get $l10
                                                        i32.const 1
                                                        i32.and
                                                        local.set $l11
                                                        local.get $l10
                                                        i32.const 2147483646
                                                        i32.and
                                                        local.set $l5
                                                        i32.const 998592
                                                        local.set $l6
                                                        i32.const 0
                                                        local.set $l8
                                                        i32.const 0
                                                        local.set $l3
                                                        loop $L44
                                                          block $B45
                                                            block $B46
                                                              local.get $l6
                                                              i32.const -20
                                                              i32.add
                                                              i32.load
                                                              i32.load offset=4
                                                              local.tee $l9
                                                              i32.const -1
                                                              i32.eq
                                                              br_if $B46
                                                              local.get $l9
                                                              local.get $l7
                                                              i32.ne
                                                              br_if $B45
                                                            end
                                                            local.get $l3
                                                            i32.const 3233936
                                                            i32.add
                                                            local.get $l8
                                                            i32.store8
                                                            i32.const 0
                                                            local.get $l3
                                                            i32.const 1
                                                            i32.add
                                                            local.tee $l3
                                                            i32.store offset=3233928
                                                          end
                                                          block $B47
                                                            block $B48
                                                              local.get $l6
                                                              i32.load
                                                              i32.load offset=4
                                                              local.tee $l9
                                                              i32.const -1
                                                              i32.eq
                                                              br_if $B48
                                                              local.get $l9
                                                              local.get $l7
                                                              i32.ne
                                                              br_if $B47
                                                            end
                                                            local.get $l3
                                                            i32.const 3233936
                                                            i32.add
                                                            local.get $l8
                                                            i32.const 1
                                                            i32.add
                                                            i32.store8
                                                            i32.const 0
                                                            local.get $l3
                                                            i32.const 1
                                                            i32.add
                                                            local.tee $l3
                                                            i32.store offset=3233928
                                                          end
                                                          local.get $l6
                                                          i32.const 40
                                                          i32.add
                                                          local.set $l6
                                                          local.get $l5
                                                          local.get $l8
                                                          i32.const 2
                                                          i32.add
                                                          local.tee $l8
                                                          i32.ne
                                                          br_if $L44
                                                        end
                                                        local.get $l11
                                                        i32.eqz
                                                        br_if $B42
                                                      end
                                                      block $B49
                                                        local.get $l8
                                                        i32.const 20
                                                        i32.mul
                                                        i32.load offset=998572
                                                        i32.load offset=4
                                                        local.tee $l6
                                                        i32.const -1
                                                        i32.eq
                                                        br_if $B49
                                                        local.get $l6
                                                        local.get $l7
                                                        i32.ne
                                                        br_if $B42
                                                      end
                                                      local.get $l3
                                                      i32.const 3233936
                                                      i32.add
                                                      local.get $l8
                                                      i32.store8
                                                      i32.const 0
                                                      local.get $l3
                                                      i32.const 1
                                                      i32.add
                                                      local.tee $l3
                                                      i32.store offset=3233928
                                                    end
                                                    local.get $l3
                                                    i32.const -1
                                                    i32.add
                                                    local.set $l6
                                                  end
                                                  i32.const 0
                                                  i32.const 0
                                                  i32.load offset=1003492
                                                  local.tee $l8
                                                  local.get $l6
                                                  local.get $l8
                                                  local.get $l6
                                                  i32.lt_s
                                                  select
                                                  local.tee $l6
                                                  i32.const 0
                                                  local.get $l6
                                                  i32.const 0
                                                  i32.gt_s
                                                  select
                                                  i32.store offset=1003492
                                                  local.get $l2
                                                  local.get $l7
                                                  i32.store
                                                  local.get $l2
                                                  local.get $l3
                                                  i32.store offset=4
                                                  local.get $l2
                                                  local.get $l10
                                                  i32.store offset=8
                                                  i32.const 273096
                                                  local.get $l2
                                                  call $f52
                                                end
                                                i32.const 0
                                                i32.const 1
                                                i32.store8 offset=1003301
                                                i32.const 0
                                                i32.const 0
                                                i32.store8 offset=1003328
                                                local.get $l2
                                                i64.const 25769803776
                                                i64.store offset=92 align=4
                                                i32.const 0
                                                i32.load offset=342204
                                                i32.const 5567072
                                                i32.add
                                                local.get $l2
                                                i32.const 92
                                                i32.add
                                                i32.const 2
                                                i32.const 0
                                                i32.const 0
                                                i32.const 0
                                                i32.const 0
                                                local.get $l2
                                                i32.const 100
                                                i32.add
                                                local.get $l2
                                                i32.const 104
                                                i32.add
                                                local.get $l2
                                                i32.const 48
                                                i32.add
                                                call $rm.rm_guest_call_fp
                                                i32.const 1
                                                i32.eq
                                                br_if $B4
                                                i32.const 2
                                                i32.const 272055
                                                i32.const 43
                                                call $rm.rm_log
                                                unreachable
                                              end
                                              block $B50
                                                local.get $l3
                                                i32.eqz
                                                br_if $B50
                                                block $B51
                                                  block $B52
                                                    i32.const 0
                                                    i32.load offset=1003304
                                                    i32.eqz
                                                    br_if $B52
                                                    i32.const 0
                                                    i32.const 0
                                                    i32.store offset=1003304
                                                    br $B51
                                                  end
                                                  block $B53
                                                    i32.const 0
                                                    i32.load8_u offset=1003302
                                                    i32.const 1
                                                    i32.ne
                                                    br_if $B53
                                                    call $f210
                                                    i32.const 0
                                                    i32.const 0
                                                    i32.load offset=1003284
                                                    i32.store offset=1003488
                                                    i32.const 0
                                                    i32.const 0
                                                    i32.store8 offset=1003302
                                                    br $B51
                                                  end
                                                  i32.const 0
                                                  i32.const 0
                                                  i32.store8 offset=1003301
                                                end
                                                local.get $l2
                                                i64.const 8589934592
                                                i64.store offset=84 align=4
                                                i32.const 0
                                                i32.const 0
                                                i32.store8 offset=1003328
                                                i32.const 0
                                                i32.load offset=342204
                                                i32.const 5567072
                                                i32.add
                                                local.get $l2
                                                i32.const 84
                                                i32.add
                                                i32.const 2
                                                i32.const 0
                                                i32.const 0
                                                i32.const 0
                                                i32.const 0
                                                local.get $l2
                                                i32.const 100
                                                i32.add
                                                local.get $l2
                                                i32.const 104
                                                i32.add
                                                local.get $l2
                                                i32.const 48
                                                i32.add
                                                call $rm.rm_guest_call_fp
                                                i32.const 1
                                                i32.eq
                                                br_if $B4
                                                i32.const 2
                                                i32.const 272055
                                                i32.const 43
                                                call $rm.rm_log
                                                unreachable
                                              end
                                              i32.const 0
                                              i32.load offset=3233912
                                              br_if $B4
                                              block $B54
                                                local.get $l8
                                                i32.eqz
                                                br_if $B54
                                                block $B55
                                                  block $B56
                                                    i32.const 0
                                                    i32.load offset=1003304
                                                    i32.eqz
                                                    br_if $B56
                                                    i32.const 0
                                                    i32.const 0
                                                    i64.load offset=1003312 align=4
                                                    i64.store offset=3233920 align=4
                                                    i32.const 0
                                                    i32.const 0
                                                    i64.load offset=1003304 align=4
                                                    i64.store offset=3233912 align=4
                                                    i32.const 0
                                                    i32.const 0
                                                    i32.store offset=1003304
                                                    br $B55
                                                  end
                                                  block $B57
                                                    i32.const 0
                                                    i32.load8_u offset=1003302
                                                    i32.const 1
                                                    i32.ne
                                                    br_if $B57
                                                    i32.const 0
                                                    local.set $l6
                                                    i32.const 0
                                                    i32.load offset=1003284
                                                    i32.const 2
                                                    i32.shl
                                                    i32.const 309968
                                                    i32.add
                                                    i32.load
                                                    local.set $l8
                                                    i32.const 0
                                                    i32.load offset=1003488
                                                    local.set $l3
                                                    i32.const 0
                                                    i32.load offset=1003264
                                                    local.set $l9
                                                    block $B58
                                                      block $B59
                                                        block $B60
                                                          loop $L61
                                                            block $B62
                                                              local.get $l6
                                                              i32.const 299380
                                                              i32.add
                                                              i32.load
                                                              local.get $l8
                                                              i32.ne
                                                              br_if $B62
                                                              local.get $l3
                                                              i32.eqz
                                                              br_if $B59
                                                              local.get $l3
                                                              i32.const -1
                                                              i32.add
                                                              local.set $l3
                                                            end
                                                            block $B63
                                                              local.get $l6
                                                              i32.const 299620
                                                              i32.add
                                                              i32.load
                                                              local.get $l8
                                                              i32.ne
                                                              br_if $B63
                                                              local.get $l3
                                                              i32.eqz
                                                              br_if $B60
                                                              local.get $l3
                                                              i32.const -1
                                                              i32.add
                                                              local.set $l3
                                                            end
                                                            local.get $l6
                                                            i32.const 480
                                                            i32.add
                                                            local.tee $l6
                                                            i32.const 10560
                                                            i32.ne
                                                            br_if $L61
                                                          end
                                                          i32.const 0
                                                          local.set $l6
                                                          br $B58
                                                        end
                                                        local.get $l6
                                                        i32.const 299616
                                                        i32.add
                                                        local.set $l6
                                                        br $B58
                                                      end
                                                      local.get $l6
                                                      i32.const 299376
                                                      i32.add
                                                      local.set $l6
                                                    end
                                                    i32.const 0
                                                    call $f45
                                                    i32.store8 offset=1003316
                                                    i32.const 0
                                                    local.get $l6
                                                    i32.store offset=1003308
                                                    i32.const 0
                                                    local.get $l9
                                                    i32.store offset=1003304
                                                    i32.const 0
                                                    i32.const 0
                                                    i32.store16 offset=1003318
                                                    i32.const 0
                                                    i32.const 0
                                                    i32.store8 offset=1003317
                                                    i32.const 0
                                                    i32.const 0
                                                    i32.store offset=1003312
                                                    br $B55
                                                  end
                                                  block $B64
                                                    i32.const 0
                                                    i32.load8_u offset=1003300
                                                    i32.const 1
                                                    i32.ne
                                                    br_if $B64
                                                    i32.const 0
                                                    i32.const 1
                                                    i32.store8 offset=1003302
                                                    i32.const 0
                                                    i32.const 0
                                                    i32.load offset=1003488
                                                    i32.store offset=1003284
                                                    i32.const 0
                                                    i32.const 0
                                                    i32.store offset=1003488
                                                    br $B55
                                                  end
                                                  i32.const 0
                                                  i32.load offset=1003492
                                                  local.tee $l6
                                                  i32.const 0
                                                  i32.load offset=3233928
                                                  i32.ge_s
                                                  br_if $B4
                                                  i32.const 0
                                                  i32.const 0
                                                  i32.load offset=1003264
                                                  i32.store offset=3233912
                                                  i32.const 0
                                                  local.get $l6
                                                  i32.const 3233936
                                                  i32.add
                                                  i32.load8_u
                                                  i32.store offset=3233920
                                                  i32.const 0
                                                  i32.const 0
                                                  i32.store offset=3233924
                                                  i32.const 0
                                                  i32.const 0
                                                  i32.store offset=3233916
                                                end
                                                local.get $l2
                                                i64.const 25769803776
                                                i64.store offset=76 align=4
                                                i32.const 0
                                                i32.const 0
                                                i32.store8 offset=1003328
                                                i32.const 0
                                                i32.load offset=342204
                                                i32.const 5567072
                                                i32.add
                                                local.get $l2
                                                i32.const 76
                                                i32.add
                                                i32.const 2
                                                i32.const 0
                                                i32.const 0
                                                i32.const 0
                                                i32.const 0
                                                local.get $l2
                                                i32.const 100
                                                i32.add
                                                local.get $l2
                                                i32.const 104
                                                i32.add
                                                local.get $l2
                                                i32.const 48
                                                i32.add
                                                call $rm.rm_guest_call_fp
                                                i32.const 1
                                                i32.eq
                                                br_if $B4
                                                i32.const 2
                                                i32.const 272055
                                                i32.const 43
                                                call $rm.rm_log
                                                unreachable
                                              end
                                              local.get $l6
                                              i32.const 32768
                                              i32.and
                                              i32.eqz
                                              br_if $B5
                                              i32.const 0
                                              i32.load8_u offset=1003300
                                              i32.const 1
                                              i32.and
                                              br_if $B5
                                              i32.const 0
                                              i32.load offset=1003492
                                              local.tee $l6
                                              i32.const 0
                                              i32.load offset=3233928
                                              i32.ge_s
                                              br_if $B4
                                              local.get $l6
                                              i32.const 3233936
                                              i32.add
                                              i32.load8_u
                                              local.tee $l6
                                              i32.const 20
                                              i32.mul
                                              i32.load offset=998580
                                              br_if $B4
                                              i32.const 0
                                              i32.const 256
                                              i32.store offset=1003316
                                              i32.const 0
                                              local.get $l6
                                              i32.store offset=1003312
                                              i32.const 0
                                              i32.const 0
                                              i32.load offset=1003264
                                              i32.store offset=1003304
                                              i32.const 0
                                              i32.const 0
                                              i32.store offset=1003308
                                              i32.const 0
                                              i32.const 0
                                              i32.store8 offset=1003328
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
                local.get $l6
                br_if $B4
              end
              i32.const 0
              i32.const 1
              i32.store8 offset=1003320
              local.get $p0
              call $rm.rm_call_next
              local.set $p0
              i32.const 0
              i32.const 0
              i32.store8 offset=1003320
              local.get $p0
              i32.eqz
              br_if $B3
              i32.const 2
              i32.const 270568
              i32.const 18
              call $rm.rm_log
              unreachable
            end
            local.get $p0
            i32.const 0
            call $f76
          end
          local.get $p1
          br_if $B0
          local.get $l4
          call $f209
          i32.eqz
          br_if $B0
          local.get $l2
          i32.const 48
          i32.add
          call $f211
          local.get $l4
          i32.const 349
          i32.add
          local.get $l2
          i32.load8_u offset=52
          call $f129
          br $B0
        end
        i32.const 1
        local.set $p1
        block $B65
          i32.const 0
          i32.load8_u offset=1003301
          br_if $B65
          i32.const 0
          i32.load offset=1003272
          i32.const 4
          i32.const 7
          i32.const 3
          i32.const 0
          i32.load8_u offset=1003303
          select
          i32.const 0
          i32.load8_u offset=1003300
          select
          i32.eq
          local.set $p1
        end
        local.get $l8
        local.set $l9
      end
      block $B66
        local.get $l9
        local.get $l4
        i32.ne
        br_if $B66
        call $f210
      end
      i32.const 0
      i32.const 0
      i32.store offset=1003256
      block $B67
        local.get $p1
        i32.eqz
        br_if $B67
        local.get $p0
        i32.const 0
        call $rm.rm_call_skip
        i32.eqz
        br_if $B0
        i32.const 2
        i32.const 272021
        i32.const 33
        call $rm.rm_log
        unreachable
      end
      local.get $p0
      call $rm.rm_call_next
      i32.eqz
      br_if $B0
      i32.const 2
      i32.const 272197
      i32.const 31
      call $rm.rm_log
      unreachable
    end
    local.get $l2
    i32.const 112
    i32.add
    global.set $stack_pointer)

  (func $f209 (type $t3) (param $p0 i32) (result i32)
    (local $l1 i32)
    (local $l2 i32)
    (local $l3 i32)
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
                local.get $p0
                i32.const 60
                i32.add
                local.get $l1
                i32.const 12
                i32.add
                i32.const 4
                call $rm.rm_guest_read_bytes
                br_if $B5
                i32.const 0
                local.set $l2
                block $B6
                  local.get $l1
                  i32.load offset=12
                  br_if $B6
                  local.get $p0
                  i32.const 64
                  i32.add
                  local.get $l1
                  i32.const 12
                  i32.add
                  i32.const 4
                  call $rm.rm_guest_read_bytes
                  br_if $B4
                  local.get $l1
                  i32.load offset=12
                  i32.const 3
                  i32.ne
                  br_if $B6
                  local.get $p0
                  i32.const 88
                  i32.add
                  local.get $l1
                  i32.const 12
                  i32.add
                  i32.const 4
                  call $rm.rm_guest_read_bytes
                  br_if $B3
                  local.get $l1
                  i32.load offset=12
                  i32.const 1
                  i32.ne
                  br_if $B6
                  local.get $p0
                  i32.const 116
                  i32.add
                  local.get $l1
                  i32.const 12
                  i32.add
                  i32.const 4
                  call $rm.rm_guest_read_bytes
                  br_if $B2
                  local.get $l1
                  i32.load offset=12
                  i32.const 5
                  i32.ne
                  br_if $B6
                  local.get $p0
                  i32.const 350
                  i32.add
                  local.get $l1
                  i32.const 12
                  i32.add
                  i32.const 1
                  call $rm.rm_guest_read_bytes
                  br_if $B1
                  block $B7
                    local.get $l1
                    i32.load8_u offset=12
                    local.tee $l3
                    i32.const 6
                    i32.eq
                    br_if $B7
                    i32.const 0
                    local.set $l2
                    local.get $l3
                    i32.const 7
                    i32.ne
                    br_if $B6
                    i32.const 0
                    i32.load8_u offset=3234044
                    i32.const 1
                    i32.and
                    i32.eqz
                    br_if $B6
                  end
                  local.get $p0
                  i32.const 132
                  i32.add
                  local.get $l1
                  i32.const 12
                  i32.add
                  i32.const 4
                  call $rm.rm_guest_read_bytes
                  br_if $B0
                  local.get $l1
                  i32.load offset=12
                  local.get $l3
                  i32.lt_u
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

  (func $f210 (type $t16)
    (local $l0 i32)
    global.get $stack_pointer
    i32.const 48
    i32.sub
    local.tee $l0
    global.set $stack_pointer
    block $B0
      block $B1
        block $B2
          block $B3
            i32.const 0
            i32.load offset=1003268
            i32.eqz
            br_if $B3
            i32.const 0
            i32.load offset=1003256
            i32.const 52
            i32.add
            local.get $l0
            i32.const 32
            i32.add
            i32.const 4
            call $rm.rm_guest_read_bytes
            br_if $B2
            local.get $l0
            i32.load offset=32
            i32.eqz
            br_if $B3
            local.get $l0
            i32.const 10
            i32.store offset=24
            local.get $l0
            i32.const 0
            i32.load offset=1003256
            i32.store offset=20
            i32.const 0
            i32.load offset=342204
            i32.const 6671164
            i32.add
            local.get $l0
            i32.const 20
            i32.add
            i32.const 2
            i32.const 0
            i32.const 0
            i32.const 0
            i32.const 0
            local.get $l0
            i32.const 28
            i32.add
            local.get $l0
            i32.const 44
            i32.add
            local.get $l0
            i32.const 32
            i32.add
            call $rm.rm_guest_call_fp
            i32.const 1
            i32.ne
            br_if $B1
            local.get $l0
            i32.load offset=28
            i32.const 0
            i32.load offset=1003268
            i32.ne
            br_if $B3
            local.get $l0
            i32.const 10
            i32.store offset=16
            local.get $l0
            i32.const 0
            i32.load offset=1003256
            i32.store offset=12
            i32.const 0
            i32.load offset=342204
            i32.const 6671300
            i32.add
            local.get $l0
            i32.const 12
            i32.add
            i32.const 2
            i32.const 0
            i32.const 0
            i32.const 0
            i32.const 0
            local.get $l0
            i32.const 28
            i32.add
            local.get $l0
            i32.const 44
            i32.add
            local.get $l0
            i32.const 32
            i32.add
            call $rm.rm_guest_call_fp
            i32.const 1
            i32.ne
            br_if $B0
          end
          i32.const 0
          i32.const 0
          i32.store offset=1003288
          i32.const 0
          i32.const 0
          i32.store offset=1003268
          local.get $l0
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
    i32.const 272055
    i32.const 43
    call $rm.rm_log
    unreachable)

  (func $f211 (type $t15) (param $p0 i32)
    (local $l1 i32)
    (local $l2 i32)
    (local $l3 i32)
    (local $l4 i32)
    i32.const 0
    i32.load8_u offset=1003301
    local.set $l1
    block $B0
      i32.const 0
      i32.load8_u offset=1003303
      i32.const 1
      i32.ne
      br_if $B0
      local.get $l1
      i32.const 1
      i32.and
      br_if $B0
      local.get $p0
      i32.const 0
      i32.store
      local.get $p0
      i32.const 7
      i32.store offset=8
      local.get $p0
      i32.const 0
      i32.load offset=1003272
      local.tee $l1
      local.get $l1
      i32.const 5
      i32.gt_s
      i32.sub
      i32.store offset=4
      local.get $p0
      i32.const 0
      i32.store offset=12
      return
    end
    block $B1
      local.get $l1
      i32.const 1
      i32.and
      i32.eqz
      br_if $B1
      block $B2
        block $B3
          i32.const 0
          i32.load8_u offset=1003300
          local.tee $l2
          i32.const 1
          i32.ne
          br_if $B3
          i32.const 17
          local.set $l3
          i32.const 0
          i32.load8_u offset=1003302
          i32.const 1
          i32.ne
          br_if $B2
          i32.const 0
          local.set $l3
          i32.const 0
          i32.load offset=1003284
          i32.const 2
          i32.shl
          i32.const 309968
          i32.add
          i32.load
          local.set $l4
          i32.const -10560
          local.set $l1
          loop $L4
            local.get $l3
            local.get $l1
            i32.const 309940
            i32.add
            i32.load
            local.get $l4
            i32.eq
            i32.add
            local.get $l1
            i32.const 310180
            i32.add
            i32.load
            local.get $l4
            i32.eq
            i32.add
            local.get $l1
            i32.const 310420
            i32.add
            i32.load
            local.get $l4
            i32.eq
            i32.add
            local.get $l1
            i32.const 310660
            i32.add
            i32.load
            local.get $l4
            i32.eq
            i32.add
            local.set $l3
            local.get $l1
            i32.const 960
            i32.add
            local.tee $l1
            br_if $L4
            br $B2
          end
        end
        i32.const 0
        i32.load offset=3233928
        local.tee $l1
        i32.const 1
        local.get $l1
        i32.const 1
        i32.gt_s
        select
        local.set $l3
      end
      local.get $p0
      i32.const 1003488
      i32.const 1003492
      local.get $l2
      i32.const 1
      i32.and
      select
      i32.load
      local.tee $l1
      i32.const 6
      i32.rem_s
      local.tee $l4
      i32.store offset=4
      local.get $p0
      local.get $l1
      local.get $l4
      i32.sub
      local.tee $l1
      i32.store
      local.get $p0
      local.get $l3
      local.get $l1
      i32.sub
      local.tee $l1
      i32.const 6
      local.get $l1
      i32.const 6
      i32.lt_s
      select
      i32.store offset=8
      local.get $p0
      local.get $l3
      i32.store offset=12
      return
    end
    local.get $p0
    i32.const 0
    i32.store
    local.get $p0
    i32.const 0
    i32.load offset=1003272
    i32.const 0
    i32.load offset=1003276
    i32.sub
    i32.store offset=4
    local.get $p0
    i32.const 5
    i32.const 6
    i32.const 0
    i32.load8_u offset=1003300
    select
    i32.store offset=8
    local.get $p0
    i32.const 0
    i32.store offset=12)

  (func $gear_ctrl (type $t15) (param $p0 i32)
    local.get $p0
    i32.const 0
    call $f208)

  (func $draw_smith (type $t15) (param $p0 i32)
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
    (local $l14 i32)
    (local $l15 i32)
    (local $l16 i32)
    (local $l17 i32)
    global.get $stack_pointer
    i32.const 624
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
                      block $B9
                        block $B10
                          block $B11
                            block $B12
                              block $B13
                                block $B14
                                  block $B15
                                    block $B16
                                      block $B17
                                        block $B18
                                          block $B19
                                            block $B20
                                              block $B21
                                                block $B22
                                                  block $B23
                                                    block $B24
                                                      block $B25
                                                        i32.const 0
                                                        i32.load offset=1003256
                                                        local.tee $l3
                                                        i32.eqz
                                                        br_if $B25
                                                        i32.const 0
                                                        i32.load8_u offset=1003300
                                                        i32.const 1
                                                        i32.and
                                                        i32.eqz
                                                        br_if $B25
                                                        local.get $l2
                                                        i32.const 76
                                                        i32.add
                                                        local.tee $l4
                                                        local.get $l1
                                                        i32.const 256
                                                        i32.add
                                                        i32.const 4
                                                        call $rm.rm_guest_read_bytes
                                                        br_if $B22
                                                        local.get $l1
                                                        i32.load offset=256
                                                        i32.const 0
                                                        i32.load offset=1003260
                                                        i32.ne
                                                        br_if $B25
                                                        local.get $l2
                                                        i32.const 84
                                                        i32.add
                                                        local.tee $l5
                                                        local.get $l1
                                                        i32.const 256
                                                        i32.add
                                                        i32.const 4
                                                        call $rm.rm_guest_read_bytes
                                                        br_if $B21
                                                        local.get $l1
                                                        i32.load offset=256
                                                        local.tee $l6
                                                        local.get $l3
                                                        i32.const 11540
                                                        i32.add
                                                        i32.ne
                                                        br_if $B25
                                                        local.get $l3
                                                        call $f206
                                                        br_if $B24
                                                      end
                                                      local.get $p0
                                                      call $rm.rm_call_next
                                                      i32.eqz
                                                      br_if $B23
                                                      i32.const 2
                                                      i32.const 272197
                                                      i32.const 31
                                                      call $rm.rm_log
                                                      unreachable
                                                    end
                                                    local.get $l1
                                                    i32.const 256
                                                    i32.add
                                                    call $f204
                                                    local.get $l6
                                                    local.get $l1
                                                    i32.const 192
                                                    i32.add
                                                    i32.const 60
                                                    call $rm.rm_guest_read_bytes
                                                    br_if $B20
                                                    i32.const 0
                                                    i32.load offset=1003500
                                                    local.get $l1
                                                    i32.const 192
                                                    i32.add
                                                    i32.const 60
                                                    call $rm.rm_guest_write_bytes
                                                    br_if $B19
                                                    block $B26
                                                      block $B27
                                                        i32.const 0
                                                        i32.load8_u offset=1003301
                                                        i32.const 1
                                                        i32.ne
                                                        br_if $B27
                                                        block $B28
                                                          block $B29
                                                            i32.const 0
                                                            i32.load8_u offset=1003300
                                                            local.tee $l7
                                                            i32.const 1
                                                            i32.ne
                                                            br_if $B29
                                                            i32.const 17
                                                            local.set $l8
                                                            i32.const 0
                                                            i32.load8_u offset=1003302
                                                            i32.const 1
                                                            i32.ne
                                                            br_if $B28
                                                            i32.const 0
                                                            local.set $l8
                                                            i32.const 0
                                                            i32.load offset=1003284
                                                            i32.const 2
                                                            i32.shl
                                                            i32.const 309968
                                                            i32.add
                                                            i32.load
                                                            local.set $l3
                                                            i32.const -10560
                                                            local.set $l2
                                                            loop $L30
                                                              local.get $l8
                                                              local.get $l2
                                                              i32.const 309940
                                                              i32.add
                                                              i32.load
                                                              local.get $l3
                                                              i32.eq
                                                              i32.add
                                                              local.get $l2
                                                              i32.const 310180
                                                              i32.add
                                                              i32.load
                                                              local.get $l3
                                                              i32.eq
                                                              i32.add
                                                              local.get $l2
                                                              i32.const 310420
                                                              i32.add
                                                              i32.load
                                                              local.get $l3
                                                              i32.eq
                                                              i32.add
                                                              local.get $l2
                                                              i32.const 310660
                                                              i32.add
                                                              i32.load
                                                              local.get $l3
                                                              i32.eq
                                                              i32.add
                                                              local.set $l8
                                                              local.get $l2
                                                              i32.const 960
                                                              i32.add
                                                              local.tee $l2
                                                              br_if $L30
                                                              br $B28
                                                            end
                                                          end
                                                          i32.const 0
                                                          i32.load offset=3233928
                                                          local.tee $l2
                                                          i32.const 1
                                                          local.get $l2
                                                          i32.const 1
                                                          i32.gt_s
                                                          select
                                                          local.set $l8
                                                        end
                                                        block $B31
                                                          local.get $l8
                                                          i32.const 1003488
                                                          i32.const 1003492
                                                          local.get $l7
                                                          i32.const 1
                                                          i32.and
                                                          select
                                                          i32.load
                                                          i32.const 6
                                                          i32.div_s
                                                          local.tee $l9
                                                          i32.const 6
                                                          i32.mul
                                                          local.tee $l10
                                                          i32.sub
                                                          local.tee $l2
                                                          i32.const 1
                                                          i32.lt_s
                                                          br_if $B31
                                                          local.get $l2
                                                          i32.const 6
                                                          local.get $l2
                                                          i32.const 6
                                                          i32.lt_u
                                                          select
                                                          local.set $l11
                                                          i32.const 0
                                                          local.set $l12
                                                          loop $L32
                                                            local.get $l12
                                                            local.get $l10
                                                            i32.add
                                                            local.tee $l13
                                                            i32.const 0
                                                            i32.const 0
                                                            i32.load8_u offset=1003302
                                                            local.tee $l14
                                                            select
                                                            local.set $l3
                                                            i32.const 0
                                                            i32.load offset=1003284
                                                            local.get $l13
                                                            local.get $l14
                                                            select
                                                            local.tee $l15
                                                            i32.const 2
                                                            i32.shl
                                                            i32.const 309968
                                                            i32.add
                                                            i32.load
                                                            local.set $l16
                                                            i32.const 1
                                                            local.set $l7
                                                            i32.const 299620
                                                            local.set $l2
                                                            block $B33
                                                              block $B34
                                                                loop $L35
                                                                  block $B36
                                                                    local.get $l2
                                                                    i32.const -240
                                                                    i32.add
                                                                    i32.load
                                                                    local.get $l16
                                                                    i32.ne
                                                                    br_if $B36
                                                                    local.get $l3
                                                                    i32.eqz
                                                                    br_if $B34
                                                                    local.get $l3
                                                                    i32.const -1
                                                                    i32.add
                                                                    local.set $l3
                                                                  end
                                                                  block $B37
                                                                    local.get $l2
                                                                    i32.load
                                                                    local.get $l16
                                                                    i32.ne
                                                                    br_if $B37
                                                                    local.get $l3
                                                                    i32.eqz
                                                                    br_if $B33
                                                                    local.get $l3
                                                                    i32.const -1
                                                                    i32.add
                                                                    local.set $l3
                                                                  end
                                                                  local.get $l2
                                                                  i32.const 480
                                                                  i32.add
                                                                  local.set $l2
                                                                  local.get $l7
                                                                  i32.const 2
                                                                  i32.add
                                                                  local.tee $l7
                                                                  i32.const 45
                                                                  i32.ne
                                                                  br_if $L35
                                                                end
                                                                i32.const 2
                                                                i32.const 268564
                                                                i32.const 16
                                                                call $rm.rm_log
                                                                unreachable
                                                              end
                                                              local.get $l7
                                                              i32.const -1
                                                              i32.add
                                                              local.set $l7
                                                            end
                                                            block $B38
                                                              block $B39
                                                                local.get $l15
                                                                br_if $B39
                                                                i32.const 263387
                                                                local.set $l15
                                                                br $B38
                                                              end
                                                              local.get $l16
                                                              i32.const 2
                                                              i32.shl
                                                              i32.load offset=299184
                                                              local.set $l15
                                                            end
                                                            block $B40
                                                              local.get $l14
                                                              i32.eqz
                                                              br_if $B40
                                                              local.get $l7
                                                              i32.const 240
                                                              i32.mul
                                                              i32.const 36
                                                              i32.const 40
                                                              local.get $l7
                                                              i32.const 38
                                                              i32.lt_u
                                                              select
                                                              i32.add
                                                              i32.load offset=299376
                                                              local.tee $l15
                                                              i32.load8_u
                                                              local.tee $l17
                                                              i32.eqz
                                                              br_if $B40
                                                              local.get $l15
                                                              i32.const 3
                                                              i32.add
                                                              local.set $l3
                                                              local.get $l17
                                                              local.set $l2
                                                              loop $L41
                                                                local.get $l2
                                                                i32.const 255
                                                                i32.and
                                                                local.set $l16
                                                                local.get $l3
                                                                i32.const -2
                                                                i32.add
                                                                i32.load8_u
                                                                local.set $l2
                                                                block $B42
                                                                  local.get $l16
                                                                  i32.const 32
                                                                  i32.ne
                                                                  br_if $B42
                                                                  local.get $l2
                                                                  i32.const 255
                                                                  i32.and
                                                                  i32.const 47
                                                                  i32.ne
                                                                  br_if $B42
                                                                  i32.const 47
                                                                  local.set $l2
                                                                  local.get $l3
                                                                  i32.const -1
                                                                  i32.add
                                                                  i32.load8_u
                                                                  i32.const 32
                                                                  i32.ne
                                                                  br_if $B42
                                                                  local.get $l1
                                                                  local.get $l3
                                                                  i32.store offset=144
                                                                  local.get $l1
                                                                  i32.const 274345
                                                                  i32.const 263588
                                                                  i32.const 0
                                                                  i32.load offset=1003280
                                                                  i32.const 0
                                                                  i32.lt_s
                                                                  select
                                                                  i32.store offset=148
                                                                  local.get $l1
                                                                  i32.const 256
                                                                  i32.add
                                                                  i32.const 80
                                                                  i32.const 274096
                                                                  local.get $l1
                                                                  i32.const 144
                                                                  i32.add
                                                                  call $f51
                                                                  drop
                                                                  local.get $l1
                                                                  i32.const 256
                                                                  i32.add
                                                                  local.set $l15
                                                                  br $B40
                                                                end
                                                                local.get $l3
                                                                i32.const 1
                                                                i32.add
                                                                local.set $l3
                                                                local.get $l2
                                                                i32.const 255
                                                                i32.and
                                                                br_if $L41
                                                              end
                                                              i32.const 0
                                                              i32.load offset=1003280
                                                              i32.const -1
                                                              i32.gt_s
                                                              br_if $B40
                                                              i32.const 0
                                                              local.set $l3
                                                              local.get $l17
                                                              local.set $l2
                                                              loop $L43
                                                                local.get $l2
                                                                i32.const 255
                                                                i32.and
                                                                local.set $l16
                                                                local.get $l15
                                                                local.get $l3
                                                                i32.add
                                                                local.tee $l14
                                                                i32.const 1
                                                                i32.add
                                                                i32.load8_u
                                                                local.set $l2
                                                                block $B44
                                                                  local.get $l16
                                                                  i32.const 231
                                                                  i32.ne
                                                                  br_if $B44
                                                                  local.get $l2
                                                                  i32.const 255
                                                                  i32.and
                                                                  i32.const 168
                                                                  i32.ne
                                                                  br_if $B44
                                                                  i32.const 168
                                                                  local.set $l2
                                                                  local.get $l14
                                                                  i32.const 2
                                                                  i32.add
                                                                  i32.load8_u
                                                                  i32.const 128
                                                                  i32.ne
                                                                  br_if $B44
                                                                  local.get $l14
                                                                  i32.const 3
                                                                  i32.add
                                                                  i32.load8_u
                                                                  i32.const 230
                                                                  i32.ne
                                                                  br_if $B44
                                                                  local.get $l14
                                                                  i32.const 4
                                                                  i32.add
                                                                  i32.load8_u
                                                                  i32.const 156
                                                                  i32.ne
                                                                  br_if $B44
                                                                  local.get $l14
                                                                  i32.const 5
                                                                  i32.add
                                                                  i32.load8_u
                                                                  i32.const 137
                                                                  i32.ne
                                                                  br_if $B44
                                                                  local.get $l14
                                                                  i32.const 6
                                                                  i32.add
                                                                  i32.load8_u
                                                                  i32.const 229
                                                                  i32.ne
                                                                  br_if $B44
                                                                  local.get $l14
                                                                  i32.const 7
                                                                  i32.add
                                                                  i32.load8_u
                                                                  i32.const 186
                                                                  i32.ne
                                                                  br_if $B44
                                                                  local.get $l14
                                                                  i32.const 8
                                                                  i32.add
                                                                  i32.load8_u
                                                                  i32.const 166
                                                                  i32.ne
                                                                  br_if $B44
                                                                  local.get $l14
                                                                  i32.const 9
                                                                  i32.add
                                                                  i32.load8_u
                                                                  i32.const 32
                                                                  i32.ne
                                                                  br_if $B44
                                                                  local.get $l15
                                                                  i32.const 10
                                                                  i32.add
                                                                  local.set $l2
                                                                  block $B45
                                                                    loop $L46
                                                                      local.get $l17
                                                                      i32.const 255
                                                                      i32.and
                                                                      local.set $l3
                                                                      local.get $l2
                                                                      i32.const -9
                                                                      i32.add
                                                                      i32.load8_u
                                                                      local.set $l17
                                                                      block $B47
                                                                        local.get $l3
                                                                        i32.const 231
                                                                        i32.ne
                                                                        br_if $B47
                                                                        local.get $l17
                                                                        i32.const 255
                                                                        i32.and
                                                                        i32.const 168
                                                                        i32.ne
                                                                        br_if $B47
                                                                        i32.const 168
                                                                        local.set $l17
                                                                        local.get $l2
                                                                        i32.const -8
                                                                        i32.add
                                                                        i32.load8_u
                                                                        i32.const 128
                                                                        i32.ne
                                                                        br_if $B47
                                                                        local.get $l2
                                                                        i32.const -7
                                                                        i32.add
                                                                        i32.load8_u
                                                                        i32.const 230
                                                                        i32.ne
                                                                        br_if $B47
                                                                        local.get $l2
                                                                        i32.const -6
                                                                        i32.add
                                                                        i32.load8_u
                                                                        i32.const 156
                                                                        i32.ne
                                                                        br_if $B47
                                                                        local.get $l2
                                                                        i32.const -5
                                                                        i32.add
                                                                        i32.load8_u
                                                                        i32.const 137
                                                                        i32.ne
                                                                        br_if $B47
                                                                        local.get $l2
                                                                        i32.const -4
                                                                        i32.add
                                                                        i32.load8_u
                                                                        i32.const 229
                                                                        i32.ne
                                                                        br_if $B47
                                                                        local.get $l2
                                                                        i32.const -3
                                                                        i32.add
                                                                        i32.load8_u
                                                                        i32.const 186
                                                                        i32.ne
                                                                        br_if $B47
                                                                        local.get $l2
                                                                        i32.const -2
                                                                        i32.add
                                                                        i32.load8_u
                                                                        i32.const 166
                                                                        i32.ne
                                                                        br_if $B47
                                                                        local.get $l2
                                                                        i32.const -1
                                                                        i32.add
                                                                        i32.load8_u
                                                                        i32.const 32
                                                                        i32.eq
                                                                        br_if $B45
                                                                      end
                                                                      local.get $l2
                                                                      i32.const 1
                                                                      i32.add
                                                                      local.set $l2
                                                                      local.get $l17
                                                                      i32.const 255
                                                                      i32.and
                                                                      br_if $L46
                                                                    end
                                                                    i32.const 0
                                                                    local.set $l2
                                                                  end
                                                                  local.get $l1
                                                                  local.get $l2
                                                                  i32.store offset=160
                                                                  local.get $l1
                                                                  i32.const 256
                                                                  i32.add
                                                                  i32.const 80
                                                                  i32.const 273756
                                                                  local.get $l1
                                                                  i32.const 160
                                                                  i32.add
                                                                  call $f51
                                                                  drop
                                                                  local.get $l1
                                                                  i32.const 256
                                                                  i32.add
                                                                  local.set $l15
                                                                  br $B40
                                                                end
                                                                local.get $l3
                                                                i32.const 1
                                                                i32.add
                                                                local.set $l3
                                                                local.get $l2
                                                                i32.const 255
                                                                i32.and
                                                                br_if $L43
                                                              end
                                                              i32.const 0
                                                              local.set $l3
                                                              local.get $l17
                                                              local.set $l2
                                                              loop $L48
                                                                local.get $l2
                                                                i32.const 255
                                                                i32.and
                                                                local.set $l16
                                                                local.get $l15
                                                                local.get $l3
                                                                i32.add
                                                                local.tee $l14
                                                                i32.const 1
                                                                i32.add
                                                                i32.load8_u
                                                                local.set $l2
                                                                block $B49
                                                                  local.get $l16
                                                                  i32.const 232
                                                                  i32.ne
                                                                  br_if $B49
                                                                  local.get $l2
                                                                  i32.const 255
                                                                  i32.and
                                                                  i32.const 135
                                                                  i32.ne
                                                                  br_if $B49
                                                                  i32.const 135
                                                                  local.set $l2
                                                                  local.get $l14
                                                                  i32.const 2
                                                                  i32.add
                                                                  i32.load8_u
                                                                  i32.const 179
                                                                  i32.ne
                                                                  br_if $B49
                                                                  local.get $l14
                                                                  i32.const 3
                                                                  i32.add
                                                                  i32.load8_u
                                                                  i32.const 229
                                                                  i32.ne
                                                                  br_if $B49
                                                                  local.get $l14
                                                                  i32.const 4
                                                                  i32.add
                                                                  i32.load8_u
                                                                  i32.const 164
                                                                  i32.ne
                                                                  br_if $B49
                                                                  local.get $l14
                                                                  i32.const 5
                                                                  i32.add
                                                                  i32.load8_u
                                                                  i32.const 169
                                                                  i32.ne
                                                                  br_if $B49
                                                                  local.get $l14
                                                                  i32.const 6
                                                                  i32.add
                                                                  i32.load8_u
                                                                  i32.const 32
                                                                  i32.ne
                                                                  br_if $B49
                                                                  local.get $l15
                                                                  i32.const 7
                                                                  i32.add
                                                                  local.set $l2
                                                                  block $B50
                                                                    loop $L51
                                                                      local.get $l17
                                                                      i32.const 255
                                                                      i32.and
                                                                      local.set $l3
                                                                      local.get $l2
                                                                      i32.const -6
                                                                      i32.add
                                                                      i32.load8_u
                                                                      local.set $l17
                                                                      block $B52
                                                                        local.get $l3
                                                                        i32.const 232
                                                                        i32.ne
                                                                        br_if $B52
                                                                        local.get $l17
                                                                        i32.const 255
                                                                        i32.and
                                                                        i32.const 135
                                                                        i32.ne
                                                                        br_if $B52
                                                                        i32.const 135
                                                                        local.set $l17
                                                                        local.get $l2
                                                                        i32.const -5
                                                                        i32.add
                                                                        i32.load8_u
                                                                        i32.const 179
                                                                        i32.ne
                                                                        br_if $B52
                                                                        local.get $l2
                                                                        i32.const -4
                                                                        i32.add
                                                                        i32.load8_u
                                                                        i32.const 229
                                                                        i32.ne
                                                                        br_if $B52
                                                                        local.get $l2
                                                                        i32.const -3
                                                                        i32.add
                                                                        i32.load8_u
                                                                        i32.const 164
                                                                        i32.ne
                                                                        br_if $B52
                                                                        local.get $l2
                                                                        i32.const -2
                                                                        i32.add
                                                                        i32.load8_u
                                                                        i32.const 169
                                                                        i32.ne
                                                                        br_if $B52
                                                                        local.get $l2
                                                                        i32.const -1
                                                                        i32.add
                                                                        i32.load8_u
                                                                        i32.const 32
                                                                        i32.eq
                                                                        br_if $B50
                                                                      end
                                                                      local.get $l2
                                                                      i32.const 1
                                                                      i32.add
                                                                      local.set $l2
                                                                      local.get $l17
                                                                      i32.const 255
                                                                      i32.and
                                                                      br_if $L51
                                                                    end
                                                                    i32.const 0
                                                                    local.set $l2
                                                                  end
                                                                  local.get $l1
                                                                  local.get $l2
                                                                  i32.store offset=176
                                                                  local.get $l1
                                                                  i32.const 256
                                                                  i32.add
                                                                  i32.const 80
                                                                  i32.const 273568
                                                                  local.get $l1
                                                                  i32.const 176
                                                                  i32.add
                                                                  call $f51
                                                                  drop
                                                                  local.get $l1
                                                                  i32.const 256
                                                                  i32.add
                                                                  local.set $l15
                                                                  br $B40
                                                                end
                                                                local.get $l3
                                                                i32.const 1
                                                                i32.add
                                                                local.set $l3
                                                                local.get $l2
                                                                i32.const 255
                                                                i32.and
                                                                br_if $L48
                                                              end
                                                            end
                                                            i32.const 0
                                                            i32.load offset=1003304
                                                            local.set $l14
                                                            i32.const 0
                                                            i32.load offset=1003280
                                                            local.set $l3
                                                            i32.const 0
                                                            i32.load offset=1003488
                                                            local.set $l2
                                                            local.get $l1
                                                            i64.const 0
                                                            i64.store offset=456
                                                            local.get $l1
                                                            i64.const 0
                                                            i64.store offset=448
                                                            local.get $l1
                                                            i64.const 0
                                                            i64.store offset=440
                                                            local.get $l1
                                                            i64.const 0
                                                            i64.store offset=432
                                                            local.get $l1
                                                            i64.const 0
                                                            i64.store offset=424
                                                            local.get $l1
                                                            i64.const 0
                                                            i64.store offset=416
                                                            block $B53
                                                              local.get $l3
                                                              i32.const 10
                                                              i32.const 0
                                                              local.get $l13
                                                              local.get $l2
                                                              i32.eq
                                                              local.tee $l13
                                                              select
                                                              i32.add
                                                              local.tee $l2
                                                              local.get $l2
                                                              i32.const 31
                                                              i32.shr_s
                                                              local.tee $l16
                                                              i32.xor
                                                              local.get $l16
                                                              i32.sub
                                                              local.tee $l16
                                                              i32.eqz
                                                              br_if $B53
                                                              local.get $l1
                                                              i32.const 416
                                                              i32.add
                                                              i32.const 32
                                                              local.get $l16
                                                              memory.fill
                                                            end
                                                            i32.const 0
                                                            i32.load offset=1003500
                                                            local.set $l16
                                                            local.get $l1
                                                            i32.const 1
                                                            i32.store offset=512
                                                            local.get $l16
                                                            local.get $l12
                                                            i32.const 3
                                                            i32.shl
                                                            local.tee $l17
                                                            i32.add
                                                            i32.const 4
                                                            i32.add
                                                            local.get $l1
                                                            i32.const 512
                                                            i32.add
                                                            i32.const 4
                                                            call $rm.rm_guest_write_bytes
                                                            br_if $B18
                                                            local.get $l1
                                                            local.get $l1
                                                            i32.const 416
                                                            i32.add
                                                            i32.const 274345
                                                            local.get $l2
                                                            i32.const 0
                                                            i32.gt_s
                                                            select
                                                            i32.store offset=128
                                                            local.get $l1
                                                            local.get $l1
                                                            i32.const 416
                                                            i32.add
                                                            i32.const 274345
                                                            local.get $l2
                                                            i32.const 0
                                                            i32.lt_s
                                                            select
                                                            i32.store offset=140
                                                            local.get $l1
                                                            i32.const 274229
                                                            i32.const 274192
                                                            i32.const 274266
                                                            local.get $l7
                                                            i32.const -8
                                                            i32.add
                                                            i32.const 36
                                                            i32.lt_u
                                                            select
                                                            local.get $l7
                                                            i32.const -10
                                                            i32.add
                                                            i32.const 34
                                                            i32.lt_u
                                                            select
                                                            i32.store offset=132
                                                            local.get $l1
                                                            i32.const 263631
                                                            i32.const 263868
                                                            local.get $l3
                                                            i32.const 0
                                                            i32.lt_s
                                                            select
                                                            local.get $l15
                                                            local.get $l13
                                                            select
                                                            local.get $l15
                                                            local.get $l14
                                                            select
                                                            i32.store offset=136
                                                            i32.const 0
                                                            i32.load offset=1003500
                                                            local.set $l2
                                                            local.get $l1
                                                            local.get $l12
                                                            i32.const 1
                                                            i32.add
                                                            local.tee $l12
                                                            i32.const 274094
                                                            local.get $l1
                                                            i32.const 128
                                                            i32.add
                                                            call $f214
                                                            i32.store offset=512
                                                            local.get $l17
                                                            local.get $l2
                                                            i32.add
                                                            i32.const 8
                                                            i32.add
                                                            local.get $l1
                                                            i32.const 512
                                                            i32.add
                                                            i32.const 4
                                                            call $rm.rm_guest_write_bytes
                                                            br_if $B17
                                                            local.get $l12
                                                            local.get $l11
                                                            i32.ne
                                                            br_if $L32
                                                          end
                                                        end
                                                        local.get $l1
                                                        i64.const 0
                                                        i64.store offset=568
                                                        local.get $l1
                                                        i64.const 0
                                                        i64.store offset=560
                                                        local.get $l1
                                                        i64.const 0
                                                        i64.store offset=552
                                                        local.get $l1
                                                        i64.const 0
                                                        i64.store offset=544
                                                        local.get $l1
                                                        i64.const 0
                                                        i64.store offset=536
                                                        local.get $l1
                                                        i64.const 0
                                                        i64.store offset=528
                                                        local.get $l1
                                                        i64.const 0
                                                        i64.store offset=520
                                                        local.get $l1
                                                        i64.const 0
                                                        i64.store offset=512
                                                        block $B54
                                                          local.get $l8
                                                          i32.const 6
                                                          i32.le_s
                                                          br_if $B54
                                                          local.get $l1
                                                          local.get $l9
                                                          i32.const 1
                                                          i32.add
                                                          i32.store offset=112
                                                          local.get $l1
                                                          local.get $l8
                                                          i32.const 5
                                                          i32.add
                                                          i32.const 6
                                                          i32.div_u
                                                          i32.store offset=116
                                                          local.get $l1
                                                          i32.const 512
                                                          i32.add
                                                          i32.const 64
                                                          i32.const 273165
                                                          local.get $l1
                                                          i32.const 112
                                                          i32.add
                                                          call $f51
                                                          drop
                                                        end
                                                        i32.const 0
                                                        local.set $l7
                                                        block $B55
                                                          i32.const 0
                                                          i32.load8_u offset=1003302
                                                          br_if $B55
                                                          i32.const 0
                                                          i32.load offset=1003488
                                                          local.tee $l15
                                                          i32.const 2
                                                          i32.shl
                                                          i32.const 309968
                                                          i32.add
                                                          i32.load
                                                          local.set $l3
                                                          block $B56
                                                            local.get $l15
                                                            i32.eqz
                                                            br_if $B56
                                                            i32.const 0
                                                            local.set $l7
                                                            i32.const 299620
                                                            local.set $l2
                                                            loop $L57
                                                              local.get $l7
                                                              i32.const 1
                                                              i32.add
                                                              local.set $l7
                                                              local.get $l2
                                                              i32.load
                                                              local.set $l16
                                                              local.get $l2
                                                              i32.const 240
                                                              i32.add
                                                              local.set $l2
                                                              local.get $l16
                                                              local.get $l3
                                                              i32.ne
                                                              br_if $L57
                                                            end
                                                          end
                                                          i32.const 274192
                                                          i32.const 274266
                                                          local.get $l7
                                                          i32.const -8
                                                          i32.add
                                                          i32.const 36
                                                          i32.lt_u
                                                          select
                                                          local.set $l2
                                                          local.get $l7
                                                          i32.const -10
                                                          i32.add
                                                          i32.const 34
                                                          i32.lt_u
                                                          local.set $l7
                                                          local.get $l15
                                                          i32.const -3
                                                          i32.add
                                                          i32.const 2
                                                          i32.lt_u
                                                          local.set $l16
                                                          block $B58
                                                            block $B59
                                                              local.get $l15
                                                              br_if $B59
                                                              i32.const 263387
                                                              local.set $l15
                                                              br $B58
                                                            end
                                                            local.get $l3
                                                            i32.const 2
                                                            i32.shl
                                                            i32.load offset=299184
                                                            local.set $l15
                                                          end
                                                          i32.const 274229
                                                          local.get $l2
                                                          local.get $l7
                                                          select
                                                          local.set $l12
                                                          i32.const 263359
                                                          i32.const 274345
                                                          local.get $l16
                                                          select
                                                          local.set $l16
                                                          i32.const 0
                                                          local.set $l7
                                                          i32.const -10560
                                                          local.set $l2
                                                          loop $L60
                                                            local.get $l7
                                                            local.get $l2
                                                            i32.const 309940
                                                            i32.add
                                                            i32.load
                                                            local.get $l3
                                                            i32.eq
                                                            i32.add
                                                            local.get $l2
                                                            i32.const 310180
                                                            i32.add
                                                            i32.load
                                                            local.get $l3
                                                            i32.eq
                                                            i32.add
                                                            local.get $l2
                                                            i32.const 310420
                                                            i32.add
                                                            i32.load
                                                            local.get $l3
                                                            i32.eq
                                                            i32.add
                                                            local.get $l2
                                                            i32.const 310660
                                                            i32.add
                                                            i32.load
                                                            local.get $l3
                                                            i32.eq
                                                            i32.add
                                                            local.set $l7
                                                            local.get $l2
                                                            i32.const 960
                                                            i32.add
                                                            local.tee $l2
                                                            br_if $L60
                                                          end
                                                          local.get $l1
                                                          local.get $l16
                                                          i32.store offset=92
                                                          local.get $l1
                                                          local.get $l7
                                                          i32.store offset=88
                                                          local.get $l1
                                                          local.get $l15
                                                          i32.store offset=84
                                                          local.get $l1
                                                          local.get $l12
                                                          i32.store offset=80
                                                          local.get $l1
                                                          i32.const 96
                                                          i32.add
                                                          local.get $l1
                                                          i32.const 512
                                                          i32.add
                                                          i32.store
                                                          i32.const 15
                                                          i32.const 273576
                                                          local.get $l1
                                                          i32.const 80
                                                          i32.add
                                                          call $f214
                                                          call $f215
                                                          br $B26
                                                        end
                                                        i32.const 0
                                                        local.set $l2
                                                        i32.const 0
                                                        i32.load offset=1003284
                                                        i32.const 2
                                                        i32.shl
                                                        i32.const 309968
                                                        i32.add
                                                        i32.load
                                                        local.set $l7
                                                        i32.const 0
                                                        i32.load offset=1003488
                                                        local.set $l3
                                                        block $B61
                                                          block $B62
                                                            block $B63
                                                              loop $L64
                                                                block $B65
                                                                  local.get $l2
                                                                  i32.const 299380
                                                                  i32.add
                                                                  i32.load
                                                                  local.get $l7
                                                                  i32.ne
                                                                  br_if $B65
                                                                  local.get $l3
                                                                  i32.eqz
                                                                  br_if $B62
                                                                  local.get $l3
                                                                  i32.const -1
                                                                  i32.add
                                                                  local.set $l3
                                                                end
                                                                block $B66
                                                                  local.get $l2
                                                                  i32.const 299620
                                                                  i32.add
                                                                  i32.load
                                                                  local.get $l7
                                                                  i32.ne
                                                                  br_if $B66
                                                                  local.get $l3
                                                                  i32.eqz
                                                                  br_if $B63
                                                                  local.get $l3
                                                                  i32.const -1
                                                                  i32.add
                                                                  local.set $l3
                                                                end
                                                                local.get $l2
                                                                i32.const 480
                                                                i32.add
                                                                local.tee $l2
                                                                i32.const 10560
                                                                i32.ne
                                                                br_if $L64
                                                              end
                                                              i32.const 0
                                                              local.set $l2
                                                              br $B61
                                                            end
                                                            local.get $l2
                                                            i32.const 299616
                                                            i32.add
                                                            local.set $l2
                                                            br $B61
                                                          end
                                                          local.get $l2
                                                          i32.const 299376
                                                          i32.add
                                                          local.set $l2
                                                        end
                                                        i32.const 0
                                                        local.set $l7
                                                        block $B67
                                                          call $f45
                                                          local.tee $l16
                                                          br_if $B67
                                                          local.get $l2
                                                          i32.load offset=12
                                                          local.set $l7
                                                        end
                                                        i32.const 0
                                                        i32.load offset=1003304
                                                        local.set $l3
                                                        local.get $l1
                                                        i32.const 416
                                                        i32.add
                                                        i32.const 310048
                                                        i32.const 88
                                                        memory.copy
                                                        i32.const 0
                                                        i32.load offset=342204
                                                        i32.const 25527480
                                                        i32.add
                                                        local.get $l1
                                                        i32.const 256
                                                        i32.add
                                                        i32.const 4
                                                        call $rm.rm_guest_read_bytes
                                                        br_if $B16
                                                        block $B68
                                                          block $B69
                                                            local.get $l1
                                                            i32.load offset=256
                                                            i32.eqz
                                                            br_if $B69
                                                            i32.const 0
                                                            i32.load offset=342204
                                                            i32.const 25527352
                                                            i32.add
                                                            local.get $l1
                                                            i32.const 256
                                                            i32.add
                                                            i32.const 4
                                                            call $rm.rm_guest_read_bytes
                                                            br_if $B15
                                                            local.get $l1
                                                            i32.load offset=256
                                                            i32.eqz
                                                            br_if $B69
                                                            local.get $l1
                                                            i32.const 256
                                                            i32.add
                                                            local.get $l2
                                                            i32.load offset=8
                                                            i32.const 0
                                                            call $f46
                                                            local.get $l1
                                                            i32.load offset=268
                                                            local.set $l15
                                                            local.get $l1
                                                            i32.load offset=264
                                                            local.set $l12
                                                            local.get $l1
                                                            i32.const 10
                                                            i32.store offset=620
                                                            local.get $l1
                                                            i32.const 0
                                                            i32.load offset=1003256
                                                            i32.store offset=616
                                                            i32.const 0
                                                            i32.load offset=342204
                                                            i32.const 6671164
                                                            i32.add
                                                            local.get $l1
                                                            i32.const 616
                                                            i32.add
                                                            i32.const 2
                                                            i32.const 0
                                                            i32.const 0
                                                            i32.const 0
                                                            i32.const 0
                                                            local.get $l1
                                                            i32.const 608
                                                            i32.add
                                                            local.get $l1
                                                            i32.const 588
                                                            i32.add
                                                            local.get $l1
                                                            i32.const 256
                                                            i32.add
                                                            call $rm.rm_guest_call_fp
                                                            i32.const 1
                                                            i32.ne
                                                            br_if $B14
                                                            local.get $l15
                                                            local.get $l12
                                                            i32.add
                                                            local.set $l15
                                                            block $B70
                                                              block $B71
                                                                block $B72
                                                                  local.get $l1
                                                                  i32.load offset=608
                                                                  local.tee $l12
                                                                  i32.eqz
                                                                  br_if $B72
                                                                  local.get $l12
                                                                  local.get $l1
                                                                  i32.const 256
                                                                  i32.add
                                                                  i32.const 4
                                                                  call $rm.rm_guest_read_bytes
                                                                  br_if $B13
                                                                  local.get $l1
                                                                  i32.load offset=256
                                                                  i32.const 0
                                                                  i32.load offset=342204
                                                                  i32.const 24569408
                                                                  i32.add
                                                                  i32.ne
                                                                  br_if $B72
                                                                  local.get $l12
                                                                  i32.const 76
                                                                  i32.add
                                                                  local.get $l1
                                                                  i32.const 256
                                                                  i32.add
                                                                  i32.const 4
                                                                  call $rm.rm_guest_read_bytes
                                                                  br_if $B12
                                                                  local.get $l1
                                                                  i32.load offset=256
                                                                  i32.const 0
                                                                  i32.load offset=1003256
                                                                  i32.const 11808
                                                                  i32.add
                                                                  i32.eq
                                                                  br_if $B71
                                                                end
                                                                call $f210
                                                                br $B70
                                                              end
                                                              block $B73
                                                                i32.const 0
                                                                i32.load offset=1003268
                                                                local.get $l12
                                                                i32.ne
                                                                br_if $B73
                                                                i32.const 0
                                                                i32.load offset=1003288
                                                                local.get $l2
                                                                i32.load offset=8
                                                                i32.ne
                                                                br_if $B73
                                                                i32.const 0
                                                                i32.load offset=1003292
                                                                local.get $l15
                                                                i32.ne
                                                                br_if $B73
                                                                i32.const 0
                                                                i32.load offset=1003296
                                                                local.get $l7
                                                                i32.eq
                                                                br_if $B70
                                                              end
                                                              i32.const 0
                                                              i32.load offset=342204
                                                              i32.const 25527208
                                                              i32.add
                                                              local.get $l1
                                                              i32.const 256
                                                              i32.add
                                                              i32.const 4
                                                              call $rm.rm_guest_read_bytes
                                                              br_if $B11
                                                              local.get $l1
                                                              i32.load offset=256
                                                              local.set $l14
                                                              i32.const 0
                                                              i32.load offset=342204
                                                              i32.const 25527212
                                                              i32.add
                                                              local.get $l1
                                                              i32.const 256
                                                              i32.add
                                                              i32.const 4
                                                              call $rm.rm_guest_read_bytes
                                                              br_if $B10
                                                              block $B74
                                                                block $B75
                                                                  local.get $l14
                                                                  i32.eqz
                                                                  br_if $B75
                                                                  local.get $l1
                                                                  i32.load offset=256
                                                                  local.tee $l13
                                                                  br_if $B74
                                                                end
                                                                call $f210
                                                                br $B70
                                                              end
                                                              local.get $l1
                                                              local.get $l14
                                                              i32.store offset=608
                                                              local.get $l1
                                                              local.get $l2
                                                              i32.load offset=8
                                                              i32.store offset=612
                                                              i32.const 0
                                                              i32.load offset=342204
                                                              i32.const 1655336
                                                              i32.add
                                                              local.get $l1
                                                              i32.const 608
                                                              i32.add
                                                              i32.const 2
                                                              i32.const 0
                                                              i32.const 0
                                                              i32.const 0
                                                              i32.const 0
                                                              local.get $l1
                                                              i32.const 580
                                                              i32.add
                                                              local.get $l1
                                                              i32.const 588
                                                              i32.add
                                                              local.get $l1
                                                              i32.const 256
                                                              i32.add
                                                              call $rm.rm_guest_call_fp
                                                              i32.const 1
                                                              i32.ne
                                                              br_if $B9
                                                              local.get $l1
                                                              local.get $l13
                                                              i32.store offset=600
                                                              local.get $l1
                                                              i32.load offset=580
                                                              local.set $l14
                                                              local.get $l1
                                                              local.get $l2
                                                              i32.load offset=8
                                                              i32.const 1
                                                              i32.shl
                                                              i32.store offset=604
                                                              i32.const 0
                                                              i32.load offset=342204
                                                              i32.const 12075284
                                                              i32.add
                                                              local.get $l1
                                                              i32.const 600
                                                              i32.add
                                                              i32.const 2
                                                              i32.const 0
                                                              i32.const 0
                                                              i32.const 0
                                                              i32.const 0
                                                              local.get $l1
                                                              i32.const 580
                                                              i32.add
                                                              local.get $l1
                                                              i32.const 588
                                                              i32.add
                                                              local.get $l1
                                                              i32.const 256
                                                              i32.add
                                                              call $rm.rm_guest_call_fp
                                                              i32.const 1
                                                              i32.ne
                                                              br_if $B8
                                                              block $B76
                                                                block $B77
                                                                  local.get $l14
                                                                  i32.eqz
                                                                  br_if $B77
                                                                  local.get $l1
                                                                  i32.load offset=580
                                                                  local.set $l13
                                                                  local.get $l14
                                                                  i32.const 8
                                                                  i32.add
                                                                  local.get $l1
                                                                  i32.const 256
                                                                  i32.add
                                                                  i32.const 4
                                                                  call $rm.rm_guest_read_bytes
                                                                  br_if $B7
                                                                  local.get $l1
                                                                  i32.load offset=256
                                                                  local.get $l2
                                                                  i32.load offset=8
                                                                  i32.ne
                                                                  br_if $B77
                                                                  local.get $l13
                                                                  br_if $B76
                                                                end
                                                                call $f210
                                                                br $B70
                                                              end
                                                              local.get $l1
                                                              i32.const 25793624
                                                              call $f64
                                                              i32.store offset=588
                                                              local.get $l14
                                                              i32.const 25
                                                              i32.add
                                                              call $f66
                                                              local.set $l17
                                                              local.get $l1
                                                              i32.const 1
                                                              i32.store offset=596
                                                              local.get $l1
                                                              local.get $l17
                                                              i32.store offset=592
                                                              i32.const 5639484
                                                              local.get $l1
                                                              i32.const 588
                                                              i32.add
                                                              i32.const 3
                                                              call $f57
                                                              local.set $l17
                                                              local.get $l1
                                                              i32.const 256
                                                              i32.add
                                                              i32.const 0
                                                              i32.const 84
                                                              memory.fill
                                                              local.get $l1
                                                              local.get $l17
                                                              i32.store offset=260
                                                              local.get $l14
                                                              i32.const 24
                                                              i32.add
                                                              call $f66
                                                              local.set $l14
                                                              local.get $l1
                                                              local.get $l13
                                                              i32.store offset=276
                                                              local.get $l1
                                                              local.get $l15
                                                              i32.const 65535
                                                              local.get $l15
                                                              i32.const 65535
                                                              i32.lt_s
                                                              select
                                                              i32.const 16
                                                              i32.shl
                                                              local.get $l7
                                                              i32.or
                                                              i32.store offset=268
                                                              local.get $l1
                                                              local.get $l14
                                                              i32.const 65536
                                                              i32.or
                                                              i32.store offset=264
                                                              i32.const 0
                                                              i32.load offset=1003496
                                                              local.get $l1
                                                              i32.const 256
                                                              i32.add
                                                              i32.const 84
                                                              call $f123
                                                              i32.const 0
                                                              local.get $l7
                                                              i32.store offset=1003296
                                                              i32.const 0
                                                              local.get $l15
                                                              i32.store offset=1003292
                                                              i32.const 0
                                                              local.get $l2
                                                              i32.load offset=8
                                                              i32.store offset=1003288
                                                              block $B78
                                                                i32.const 0
                                                                i32.load offset=1003268
                                                                local.get $l12
                                                                i32.eq
                                                                br_if $B78
                                                                i32.const 0
                                                                local.get $l12
                                                                i32.store offset=1003268
                                                                local.get $l1
                                                                i32.const 10
                                                                i32.store offset=584
                                                                local.get $l1
                                                                i32.const 0
                                                                i32.load offset=1003256
                                                                i32.store offset=580
                                                                i32.const 6671264
                                                                local.get $l1
                                                                i32.const 580
                                                                i32.add
                                                                i32.const 2
                                                                call $f57
                                                                drop
                                                              end
                                                              local.get $l12
                                                              i32.const 80
                                                              i32.add
                                                              local.set $l12
                                                              local.get $l12
                                                              local.get $l12
                                                              call $f66
                                                              i32.const 1
                                                              i32.or
                                                              call $f129
                                                            end
                                                            block $B79
                                                              block $B80
                                                                local.get $l15
                                                                i32.const 99
                                                                i32.gt_s
                                                                br_if $B80
                                                                i32.const 0
                                                                i32.load offset=1003268
                                                                i32.eqz
                                                                br_if $B80
                                                                local.get $l1
                                                                i32.const 0
                                                                i32.store8 offset=416
                                                                br $B79
                                                              end
                                                              local.get $l2
                                                              i32.load offset=8
                                                              local.set $l12
                                                              local.get $l1
                                                              local.get $l7
                                                              i32.store offset=72
                                                              local.get $l1
                                                              local.get $l15
                                                              i32.store offset=68
                                                              local.get $l1
                                                              i32.const 263605
                                                              i32.const 263618
                                                              local.get $l12
                                                              i32.const 343
                                                              i32.eq
                                                              select
                                                              i32.store offset=64
                                                              local.get $l1
                                                              i32.const 416
                                                              i32.add
                                                              i32.const 88
                                                              i32.const 273330
                                                              local.get $l1
                                                              i32.const 64
                                                              i32.add
                                                              call $f51
                                                              drop
                                                            end
                                                            i32.const 264235
                                                            i32.const 274345
                                                            local.get $l16
                                                            select
                                                            local.set $l15
                                                            br $B68
                                                          end
                                                          call $f210
                                                          i32.const 274345
                                                          local.set $l15
                                                        end
                                                        block $B81
                                                          local.get $l3
                                                          i32.eqz
                                                          br_if $B81
                                                          local.get $l1
                                                          local.get $l2
                                                          i32.load offset=36
                                                          i32.store offset=48
                                                          local.get $l1
                                                          i32.const 256
                                                          i32.add
                                                          i32.const 160
                                                          i32.const 263657
                                                          local.get $l1
                                                          i32.const 48
                                                          i32.add
                                                          call $f51
                                                          drop
                                                        end
                                                        i32.const 267000
                                                        local.set $l7
                                                        block $B82
                                                          local.get $l2
                                                          i32.load
                                                          i32.const 322
                                                          i32.eq
                                                          br_if $B82
                                                          i32.const 272964
                                                          i32.const 274345
                                                          local.get $l2
                                                          i32.load offset=28
                                                          select
                                                          local.set $l7
                                                        end
                                                        i32.const 1003328
                                                        local.get $l1
                                                        i32.const 256
                                                        i32.add
                                                        i32.const 265403
                                                        local.get $l3
                                                        select
                                                        i32.const 0
                                                        i32.load8_u offset=1003328
                                                        select
                                                        local.set $l12
                                                        i32.const 274229
                                                        local.set $l16
                                                        block $B83
                                                          local.get $l2
                                                          i32.load offset=4
                                                          i32.const -1
                                                          i32.gt_s
                                                          br_if $B83
                                                          i32.const 274192
                                                          i32.const 274266
                                                          local.get $l2
                                                          i32.load offset=8
                                                          i32.const 344
                                                          i32.eq
                                                          select
                                                          local.set $l16
                                                        end
                                                        local.get $l2
                                                        i32.load offset=16
                                                        local.set $l2
                                                        local.get $l1
                                                        i32.const 20
                                                        i32.add
                                                        local.get $l15
                                                        i32.store
                                                        local.get $l1
                                                        i32.const 24
                                                        i32.add
                                                        i32.const 263478
                                                        i32.const 263923
                                                        local.get $l3
                                                        select
                                                        i32.store
                                                        local.get $l1
                                                        i32.const 28
                                                        i32.add
                                                        i32.const 264303
                                                        i32.const 263848
                                                        local.get $l3
                                                        select
                                                        i32.store
                                                        local.get $l1
                                                        i32.const 32
                                                        i32.add
                                                        local.get $l7
                                                        i32.store
                                                        local.get $l1
                                                        local.get $l12
                                                        i32.store
                                                        local.get $l1
                                                        local.get $l16
                                                        i32.store offset=4
                                                        local.get $l1
                                                        local.get $l2
                                                        i32.store offset=8
                                                        local.get $l1
                                                        i32.const 0
                                                        i32.load offset=998568
                                                        i32.store offset=12
                                                        local.get $l1
                                                        i32.const 16
                                                        i32.add
                                                        local.get $l1
                                                        i32.const 416
                                                        i32.add
                                                        i32.store
                                                        local.get $l1
                                                        i32.const 36
                                                        i32.add
                                                        local.get $l1
                                                        i32.const 512
                                                        i32.add
                                                        i32.store
                                                        i32.const 15
                                                        i32.const 273960
                                                        local.get $l1
                                                        call $f214
                                                        call $f215
                                                        br $B26
                                                      end
                                                      i32.const 0
                                                      i32.load offset=1003500
                                                      local.set $l2
                                                      local.get $l1
                                                      i32.const 1
                                                      i32.store offset=256
                                                      local.get $l2
                                                      i32.const 36
                                                      i32.add
                                                      local.get $l1
                                                      i32.const 256
                                                      i32.add
                                                      i32.const 4
                                                      call $rm.rm_guest_write_bytes
                                                      br_if $B6
                                                      i32.const 0
                                                      i32.load offset=1003500
                                                      local.set $l2
                                                      local.get $l1
                                                      i32.const 1
                                                      i32.const 263881
                                                      i32.const 0
                                                      call $f214
                                                      i32.store offset=256
                                                      local.get $l2
                                                      i32.const 40
                                                      i32.add
                                                      local.get $l1
                                                      i32.const 256
                                                      i32.add
                                                      i32.const 4
                                                      call $rm.rm_guest_write_bytes
                                                      br_if $B5
                                                      i32.const 0
                                                      i32.load offset=1003272
                                                      i32.const 4
                                                      i32.ne
                                                      br_if $B26
                                                      i32.const 15
                                                      i32.const 265179
                                                      i32.const 0
                                                      call $f214
                                                      call $f215
                                                    end
                                                    i32.const 0
                                                    i32.load offset=1003260
                                                    local.set $l2
                                                    local.get $l1
                                                    i32.const 0
                                                    i32.load offset=1003324
                                                    i32.store offset=256
                                                    local.get $l4
                                                    local.get $l1
                                                    i32.const 256
                                                    i32.add
                                                    i32.const 4
                                                    call $rm.rm_guest_write_bytes
                                                    br_if $B4
                                                    local.get $l1
                                                    i32.const 0
                                                    i32.load offset=1003500
                                                    i32.store offset=256
                                                    local.get $l5
                                                    local.get $l1
                                                    i32.const 256
                                                    i32.add
                                                    i32.const 4
                                                    call $rm.rm_guest_write_bytes
                                                    br_if $B3
                                                    local.get $p0
                                                    call $rm.rm_call_next
                                                    local.set $l3
                                                    local.get $l1
                                                    local.get $l2
                                                    i32.store offset=256
                                                    local.get $l4
                                                    local.get $l1
                                                    i32.const 256
                                                    i32.add
                                                    i32.const 4
                                                    call $rm.rm_guest_write_bytes
                                                    br_if $B2
                                                    local.get $l1
                                                    local.get $l6
                                                    i32.store offset=256
                                                    local.get $l5
                                                    local.get $l1
                                                    i32.const 256
                                                    i32.add
                                                    i32.const 4
                                                    call $rm.rm_guest_write_bytes
                                                    br_if $B1
                                                    local.get $l3
                                                    br_if $B0
                                                  end
                                                  local.get $l1
                                                  i32.const 624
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
    unreachable)

  (func $f214 (type $t0) (param $p0 i32) (param $p1 i32) (param $p2 i32) (result i32)
    (local $l3 i32)
    global.get $stack_pointer
    i32.const 400
    i32.sub
    local.tee $l3
    global.set $stack_pointer
    block $B0
      block $B1
        local.get $p0
        i32.const 16
        i32.ge_u
        br_if $B1
        local.get $l3
        local.get $p2
        i32.store offset=12
        local.get $l3
        i32.const 16
        i32.add
        i32.const 384
        local.get $p1
        local.get $p2
        call $f68
        local.set $p2
        i32.const 0
        i32.load offset=1003324
        local.get $p0
        i32.const 384
        i32.mul
        i32.add
        i32.const 96
        i32.add
        local.tee $p0
        local.get $l3
        i32.const 16
        i32.add
        local.get $p2
        i32.const 1
        i32.add
        call $rm.rm_guest_write_bytes
        br_if $B0
        local.get $l3
        i32.const 400
        i32.add
        global.set $stack_pointer
        local.get $p0
        return
      end
      i32.const 2
      i32.const 271568
      i32.const 27
      call $rm.rm_log
      unreachable
    end
    i32.const 2
    i32.const 272147
    i32.const 49
    call $rm.rm_log
    unreachable)

  (func $f215 (type $t15) (param $p0 i32)
    (local $l1 i32)
    (local $l2 i32)
    global.get $stack_pointer
    i32.const 64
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
                      i32.const 0
                      i32.load offset=342204
                      i32.const 25793624
                      i32.add
                      local.get $l1
                      i32.const 48
                      i32.add
                      i32.const 4
                      call $rm.rm_guest_read_bytes
                      br_if $B8
                      block $B9
                        local.get $l1
                        i32.load offset=48
                        local.tee $l2
                        i32.eqz
                        br_if $B9
                        local.get $l1
                        i32.const 0
                        i32.store offset=40
                        local.get $l1
                        local.get $l2
                        i32.store offset=36
                        i32.const 0
                        i32.load offset=342204
                        i32.const 5624500
                        i32.add
                        local.get $l1
                        i32.const 36
                        i32.add
                        i32.const 2
                        i32.const 0
                        i32.const 0
                        i32.const 0
                        i32.const 0
                        local.get $l1
                        i32.const 44
                        i32.add
                        local.get $l1
                        i32.const 60
                        i32.add
                        local.get $l1
                        i32.const 48
                        i32.add
                        call $rm.rm_guest_call_fp
                        i32.const 1
                        i32.ne
                        br_if $B7
                        local.get $l1
                        i32.load offset=44
                        local.tee $l2
                        i32.eqz
                        br_if $B9
                        local.get $l2
                        i32.const 52
                        i32.add
                        local.get $l1
                        i32.const 48
                        i32.add
                        i32.const 4
                        call $rm.rm_guest_read_bytes
                        br_if $B6
                        local.get $l1
                        i32.load offset=48
                        i32.eqz
                        br_if $B9
                        local.get $l1
                        i32.const 4
                        i32.store offset=32
                        local.get $l1
                        local.get $l2
                        i32.store offset=28
                        i32.const 0
                        i32.load offset=342204
                        i32.const 6671164
                        i32.add
                        local.get $l1
                        i32.const 28
                        i32.add
                        i32.const 2
                        i32.const 0
                        i32.const 0
                        i32.const 0
                        i32.const 0
                        local.get $l1
                        i32.const 44
                        i32.add
                        local.get $l1
                        i32.const 60
                        i32.add
                        local.get $l1
                        i32.const 48
                        i32.add
                        call $rm.rm_guest_call_fp
                        i32.const 1
                        i32.ne
                        br_if $B5
                        local.get $l1
                        i32.load offset=44
                        local.tee $l2
                        i32.eqz
                        br_if $B9
                        local.get $l2
                        local.get $l1
                        i32.const 48
                        i32.add
                        i32.const 4
                        call $rm.rm_guest_read_bytes
                        br_if $B4
                        local.get $l1
                        i32.load offset=48
                        i32.const 0
                        i32.load offset=342204
                        i32.const 24607680
                        i32.add
                        i32.ne
                        br_if $B9
                        local.get $l2
                        i32.const 36
                        i32.add
                        local.get $l1
                        i32.const 48
                        i32.add
                        i32.const 4
                        call $rm.rm_guest_read_bytes
                        br_if $B3
                        local.get $l1
                        i32.load offset=48
                        i32.eqz
                        br_if $B9
                        local.get $l1
                        local.get $p0
                        i32.store offset=24
                        local.get $l1
                        i64.const 4294967305
                        i64.store offset=16 align=4
                        local.get $l1
                        local.get $l2
                        i32.store offset=12
                        i32.const 0
                        i32.load offset=342204
                        i32.const 5695496
                        i32.add
                        local.get $l1
                        i32.const 12
                        i32.add
                        i32.const 4
                        i32.const 0
                        i32.const 0
                        i32.const 0
                        i32.const 0
                        local.get $l1
                        i32.const 44
                        i32.add
                        local.get $l1
                        i32.const 60
                        i32.add
                        local.get $l1
                        i32.const 48
                        i32.add
                        call $rm.rm_guest_call_fp
                        i32.const 1
                        i32.ne
                        br_if $B2
                        local.get $l1
                        i32.const 255
                        i32.store8 offset=48
                        local.get $l2
                        i32.const 84
                        i32.add
                        local.get $l1
                        i32.const 48
                        i32.add
                        i32.const 1
                        call $rm.rm_guest_write_bytes
                        br_if $B1
                        i32.const 0
                        i32.load8_u offset=1003300
                        br_if $B9
                        i32.const 0
                        i32.load offset=1003256
                        local.set $l2
                        local.get $l1
                        i32.const 1
                        i32.store8 offset=48
                        local.get $l2
                        i32.const 864
                        i32.add
                        local.get $l1
                        i32.const 48
                        i32.add
                        i32.const 1
                        call $rm.rm_guest_write_bytes
                        br_if $B0
                      end
                      local.get $l1
                      i32.const 64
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

  (func $draw_gear (type $t15) (param $p0 i32)
    (local $l1 i32)
    (local $l2 i32)
    (local $l3 i32)
    (local $l4 i32)
    (local $l5 i32)
    (local $l6 i32)
    (local $l7 i32)
    (local $l8 i32)
    (local $l9 i32)
    global.get $stack_pointer
    i32.const 64
    i32.sub
    local.tee $l1
    global.set $stack_pointer
    local.get $p0
    i32.const 0
    call $rm.rm_call_arg
    local.set $p0
    block $B0
      block $B1
        block $B2
          block $B3
            i32.const 0
            i32.load offset=1003256
            local.tee $l2
            i32.eqz
            br_if $B3
            i32.const 0
            i32.load8_u offset=1003300
            i32.const 1
            i32.and
            br_if $B3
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
                                i32.const 152
                                i32.add
                                local.get $l1
                                i32.const 48
                                i32.add
                                i32.const 4
                                call $rm.rm_guest_read_bytes
                                br_if $B13
                                local.get $l1
                                i32.load offset=48
                                br_if $B3
                                local.get $p0
                                i32.const 84
                                i32.add
                                local.get $l1
                                i32.const 48
                                i32.add
                                i32.const 4
                                call $rm.rm_guest_read_bytes
                                br_if $B12
                                local.get $l1
                                i32.load offset=48
                                local.get $l2
                                i32.const 300
                                i32.add
                                i32.ne
                                br_if $B3
                                local.get $p0
                                i32.const 156
                                i32.add
                                local.get $l1
                                i32.const 48
                                i32.add
                                i32.const 4
                                call $rm.rm_guest_read_bytes
                                br_if $B11
                                local.get $l1
                                i32.load offset=48
                                i32.const 3
                                i32.ne
                                br_if $B3
                                local.get $p0
                                i32.const 36
                                i32.add
                                local.get $l1
                                i32.const 48
                                i32.add
                                i32.const 4
                                call $rm.rm_guest_read_bytes
                                br_if $B10
                                local.get $l1
                                i32.load offset=48
                                i32.eqz
                                br_if $B3
                                local.get $p0
                                i32.const 180
                                i32.add
                                local.get $l1
                                i32.const 48
                                i32.add
                                i32.const 4
                                call $rm.rm_guest_read_bytes
                                br_if $B9
                                local.get $l1
                                i32.load offset=48
                                i32.eqz
                                br_if $B3
                                local.get $l2
                                call $f209
                                i32.eqz
                                br_if $B3
                                block $B14
                                  i32.const 0
                                  i32.load8_u offset=1003301
                                  i32.const 1
                                  i32.ne
                                  br_if $B14
                                  local.get $p0
                                  call $f217
                                  br $B3
                                end
                                i32.const 0
                                i32.load offset=1003272
                                i32.const 0
                                i32.load offset=1003276
                                i32.sub
                                local.set $l3
                                i32.const 0
                                i32.load8_u offset=1003303
                                br_if $B5
                                local.get $p0
                                i32.const 173
                                i32.add
                                local.set $l4
                                i32.const 274752
                                local.set $l5
                                i32.const 0
                                local.set $l2
                                loop $L15
                                  block $B16
                                    block $B17
                                      local.get $l2
                                      i32.const 0
                                      i32.load offset=1003276
                                      local.tee $l6
                                      i32.add
                                      local.tee $l7
                                      i32.const 3
                                      i32.ne
                                      br_if $B17
                                      local.get $p0
                                      local.get $l5
                                      i32.load
                                      i32.const 0
                                      i32.const 264364
                                      i32.const 0
                                      call $f214
                                      local.get $l3
                                      local.get $l2
                                      i32.eq
                                      i32.const 1
                                      call $f218
                                      br $B16
                                    end
                                    local.get $l5
                                    i32.load
                                    local.set $l8
                                    i32.const 0
                                    i32.load offset=342204
                                    i32.const 25793056
                                    i32.add
                                    local.get $l1
                                    i32.const 48
                                    i32.add
                                    i32.const 4
                                    call $rm.rm_guest_read_bytes
                                    br_if $B8
                                    local.get $l1
                                    i64.const 94489280513
                                    i64.store offset=16 align=4
                                    local.get $l1
                                    local.get $l1
                                    i32.load offset=48
                                    i32.store offset=12
                                    local.get $l1
                                    local.get $l2
                                    local.get $l6
                                    local.get $l7
                                    i32.const 3
                                    i32.gt_s
                                    local.tee $l7
                                    i32.sub
                                    i32.add
                                    i32.const 2
                                    i32.shl
                                    i32.const 274720
                                    i32.add
                                    i32.load
                                    i32.store offset=24
                                    i32.const 0
                                    i32.load offset=342204
                                    i32.const 5618368
                                    i32.add
                                    local.get $l1
                                    i32.const 12
                                    i32.add
                                    i32.const 4
                                    i32.const 0
                                    i32.const 0
                                    i32.const 0
                                    i32.const 0
                                    local.get $l1
                                    i32.const 44
                                    i32.add
                                    local.get $l1
                                    i32.const 60
                                    i32.add
                                    local.get $l1
                                    i32.const 48
                                    i32.add
                                    call $rm.rm_guest_call_fp
                                    i32.const 1
                                    i32.ne
                                    br_if $B7
                                    local.get $l1
                                    i32.load offset=44
                                    local.set $l9
                                    local.get $l4
                                    local.get $l2
                                    i32.add
                                    local.get $l6
                                    i32.const -1
                                    i32.const 0
                                    local.get $l7
                                    select
                                    i32.add
                                    i32.add
                                    local.get $l1
                                    i32.const 48
                                    i32.add
                                    i32.const 1
                                    call $rm.rm_guest_read_bytes
                                    br_if $B6
                                    local.get $p0
                                    local.get $l8
                                    local.get $l9
                                    local.get $l3
                                    local.get $l2
                                    i32.eq
                                    local.get $l1
                                    i32.load8_u offset=48
                                    i32.const 0
                                    i32.ne
                                    call $f218
                                  end
                                  local.get $l5
                                  i32.const 4
                                  i32.add
                                  local.set $l5
                                  local.get $l2
                                  i32.const 1
                                  i32.add
                                  local.tee $l2
                                  i32.const 6
                                  i32.ne
                                  br_if $L15
                                  br $B4
                                end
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
              local.get $l3
              i32.const 6
              i32.lt_s
              br_if $B3
              local.get $l3
              i32.const -3
              i32.add
              local.set $l8
              i32.const 8
              local.set $l2
              i32.const 0
              local.set $l5
              loop $L18
                local.get $l2
                i32.const 274752
                i32.add
                i32.load
                local.set $l6
                i32.const 0
                i32.load offset=342204
                i32.const 25793056
                i32.add
                local.get $l1
                i32.const 48
                i32.add
                i32.const 4
                call $rm.rm_guest_read_bytes
                br_if $B2
                local.get $l1
                i64.const 94489280513
                i64.store offset=32 align=4
                local.get $l1
                local.get $l1
                i32.load offset=48
                i32.store offset=28
                local.get $l1
                local.get $l2
                i32.const 274720
                i32.add
                i32.load
                i32.store offset=40
                i32.const 0
                i32.load offset=342204
                i32.const 5618368
                i32.add
                local.get $l1
                i32.const 28
                i32.add
                i32.const 4
                i32.const 0
                i32.const 0
                i32.const 0
                i32.const 0
                local.get $l1
                i32.const 44
                i32.add
                local.get $l1
                i32.const 60
                i32.add
                local.get $l1
                i32.const 48
                i32.add
                call $rm.rm_guest_call_fp
                i32.const 1
                i32.ne
                br_if $B1
                local.get $l1
                i32.load offset=44
                local.set $l7
                local.get $p0
                local.get $l5
                i32.add
                i32.const 175
                i32.add
                local.get $l1
                i32.const 48
                i32.add
                i32.const 1
                call $rm.rm_guest_read_bytes
                br_if $B0
                local.get $p0
                local.get $l6
                local.get $l7
                local.get $l8
                local.get $l5
                i32.eq
                local.get $l1
                i32.load8_u offset=48
                i32.const 0
                i32.ne
                call $f218
                local.get $l2
                i32.const 4
                i32.add
                local.set $l2
                local.get $l5
                i32.const 1
                i32.add
                local.tee $l5
                i32.const 4
                i32.ne
                br_if $L18
              end
              local.get $p0
              i32.const 32
              i32.const 0
              i32.const 264364
              i32.const 0
              call $f214
              local.get $l3
              i32.const 7
              i32.eq
              i32.const 1
              call $f218
            end
            i32.const 0
            i32.load offset=1003272
            i32.const 4
            i32.const 7
            i32.const 3
            i32.const 0
            i32.load8_u offset=1003303
            select
            i32.const 0
            i32.load8_u offset=1003300
            select
            i32.ne
            br_if $B3
            i32.const 15
            i32.const 265434
            i32.const 0
            call $f214
            call $f215
          end
          local.get $l1
          i32.const 64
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
    unreachable)

  (func $f217 (type $t15) (param $p0 i32)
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
    (local $l14 i32)
    (local $l15 i32)
    (local $l16 i32)
    (local $l17 i64)
    (local $l18 i64)
    global.get $stack_pointer
    i32.const 736
    i32.sub
    local.tee $l1
    global.set $stack_pointer
    block $B0
      block $B1
        i32.const 0
        i32.load8_u offset=1003300
        local.tee $l2
        i32.const 1
        i32.ne
        br_if $B1
        i32.const 17
        local.set $l3
        i32.const 0
        i32.load8_u offset=1003302
        i32.const 1
        i32.ne
        br_if $B0
        i32.const 0
        local.set $l3
        i32.const 0
        i32.load offset=1003284
        i32.const 2
        i32.shl
        i32.const 309968
        i32.add
        i32.load
        local.set $l4
        i32.const -10560
        local.set $l5
        loop $L2
          local.get $l3
          local.get $l5
          i32.const 309940
          i32.add
          i32.load
          local.get $l4
          i32.eq
          i32.add
          local.get $l5
          i32.const 310180
          i32.add
          i32.load
          local.get $l4
          i32.eq
          i32.add
          local.get $l5
          i32.const 310420
          i32.add
          i32.load
          local.get $l4
          i32.eq
          i32.add
          local.get $l5
          i32.const 310660
          i32.add
          i32.load
          local.get $l4
          i32.eq
          i32.add
          local.set $l3
          local.get $l5
          i32.const 960
          i32.add
          local.tee $l5
          br_if $L2
          br $B0
        end
      end
      i32.const 0
      i32.load offset=3233928
      local.tee $l5
      i32.const 1
      local.get $l5
      i32.const 1
      i32.gt_s
      select
      local.set $l3
    end
    i32.const 1003488
    i32.const 1003492
    local.get $l2
    i32.const 1
    i32.and
    select
    i32.load
    local.set $l6
    local.get $l1
    i32.const 576
    i32.add
    i32.const 0
    i32.load offset=1003264
    local.tee $l7
    call $f50
    local.get $l1
    i64.const 0
    i64.store offset=568
    local.get $l1
    i64.const 0
    i64.store offset=560
    local.get $l1
    i64.const 0
    i64.store offset=552
    local.get $l1
    i64.const 0
    i64.store offset=544
    local.get $l1
    i32.const 0
    i32.const 264355
    i32.const 0
    call $f214
    i32.store offset=544
    local.get $l1
    local.get $l7
    i32.const 16
    i32.shr_u
    i32.const -1
    i32.add
    local.tee $l8
    i32.const 2
    i32.shl
    i32.const 299184
    i32.add
    i32.load
    i32.store offset=256
    local.get $l1
    local.get $l7
    i32.const 65535
    i32.and
    i32.store offset=260
    local.get $l1
    local.get $l1
    i32.load offset=576
    i32.store offset=264
    local.get $l1
    i32.const 1
    i32.const 271747
    local.get $l1
    i32.const 256
    i32.add
    call $f214
    i32.store offset=548
    local.get $l6
    i32.const 6
    i32.div_s
    local.set $l9
    i32.const 2
    local.set $l5
    block $B3
      block $B4
        i32.const 0
        i32.load offset=998568
        local.tee $l10
        i32.const 1
        i32.lt_s
        br_if $B4
        i32.const 998588
        local.set $l4
        i32.const 0
        local.set $l2
        i32.const 2
        local.set $l5
        block $B5
          block $B6
            loop $L7
              block $B8
                local.get $l4
                i32.const -8
                i32.add
                i32.load
                local.get $l7
                i32.ne
                br_if $B8
                local.get $l4
                i32.const -4
                i32.add
                i32.load
                local.set $l11
                local.get $l4
                i32.load
                local.set $l12
                local.get $l4
                i32.const -16
                i32.add
                i32.load
                local.set $l10
                block $B9
                  block $B10
                    block $B11
                      block $B12
                        block $B13
                          local.get $l4
                          i32.const -12
                          i32.add
                          i32.load
                          local.tee $l13
                          i32.load offset=20
                          local.tee $l14
                          i32.eqz
                          br_if $B13
                          local.get $l13
                          i32.load
                          local.set $l13
                          br $B12
                        end
                        local.get $l13
                        i32.load
                        local.set $l13
                        local.get $l10
                        i32.load offset=40
                        local.tee $l14
                        i32.eqz
                        br_if $B11
                      end
                      local.get $l13
                      i32.const 6
                      i32.eq
                      br_if $B10
                      local.get $l1
                      local.get $l14
                      i32.store offset=240
                      local.get $l1
                      i32.const 416
                      i32.add
                      i32.const 120
                      i32.const 274181
                      local.get $l1
                      i32.const 240
                      i32.add
                      call $f51
                      local.set $l14
                      br $B9
                    end
                    local.get $l13
                    i32.const 2
                    i32.shl
                    i32.const 309936
                    i32.add
                    i32.load
                    local.set $l14
                  end
                  local.get $l1
                  local.get $l11
                  i32.store offset=228
                  local.get $l1
                  local.get $l14
                  i32.store offset=224
                  local.get $l1
                  i32.const 416
                  i32.add
                  i32.const 120
                  i32.const 273288
                  local.get $l1
                  i32.const 224
                  i32.add
                  call $f51
                  local.set $l14
                end
                block $B14
                  local.get $l12
                  i32.eqz
                  br_if $B14
                  local.get $l1
                  local.get $l12
                  i32.store offset=208
                  local.get $l1
                  i32.const 416
                  i32.add
                  local.get $l14
                  i32.add
                  i32.const 120
                  local.get $l14
                  i32.sub
                  i32.const 272334
                  local.get $l1
                  i32.const 208
                  i32.add
                  call $f51
                  drop
                end
                local.get $l5
                i32.const 5
                i32.ge_s
                br_if $B6
                i32.const 274229
                local.set $l12
                block $B15
                  local.get $l10
                  i32.load offset=4
                  i32.const -1
                  i32.gt_s
                  br_if $B15
                  i32.const 274192
                  i32.const 274266
                  local.get $l10
                  i32.load offset=8
                  i32.const 344
                  i32.eq
                  select
                  local.set $l12
                end
                local.get $l1
                local.get $l12
                i32.store offset=192
                local.get $l1
                local.get $l1
                i32.const 416
                i32.add
                i32.store offset=196
                local.get $l1
                i32.const 544
                i32.add
                local.get $l5
                i32.const 2
                i32.shl
                i32.add
                local.get $l5
                i32.const 274096
                local.get $l1
                i32.const 192
                i32.add
                call $f214
                i32.store
                local.get $l5
                i32.const 1
                i32.add
                local.set $l5
                i32.const 0
                i32.load offset=998568
                local.set $l10
              end
              local.get $l4
              i32.const 20
              i32.add
              local.set $l4
              local.get $l2
              i32.const 1
              i32.add
              local.tee $l2
              local.get $l10
              i32.ge_s
              br_if $B5
              br $L7
            end
          end
          i32.const 2
          i32.const 271596
          i32.const 18
          call $rm.rm_log
          unreachable
        end
        local.get $l5
        i32.const 4
        i32.gt_s
        br_if $B3
      end
      local.get $l1
      i32.const 544
      i32.add
      local.get $l5
      i32.const 2
      i32.shl
      i32.add
      local.set $l4
      loop $L16
        local.get $l4
        local.get $l5
        i32.const 264247
        i32.const 0
        call $f214
        i32.store
        local.get $l4
        i32.const 4
        i32.add
        local.set $l4
        local.get $l5
        i32.const 1
        i32.add
        local.tee $l5
        i32.const 5
        i32.ne
        br_if $L16
      end
    end
    local.get $l1
    local.get $l1
    i32.load offset=584
    i32.store offset=176
    local.get $l1
    local.get $l1
    i32.load offset=596
    i32.store offset=180
    local.get $l1
    i32.const 273566
    i32.store offset=184
    local.get $l1
    i32.const 5
    i32.const 273936
    local.get $l1
    i32.const 176
    i32.add
    call $f214
    local.tee $l5
    i32.store offset=564
    local.get $l1
    local.get $l1
    i32.load offset=588
    i32.store offset=160
    local.get $l1
    local.get $l1
    i32.load offset=600
    i32.store offset=164
    local.get $l1
    local.get $l1
    i32.load offset=592
    local.tee $l4
    i32.store offset=168
    local.get $l1
    i32.const 6
    i32.const 273215
    i32.const 273251
    local.get $l4
    select
    local.get $l1
    i32.const 160
    i32.add
    call $f214
    local.tee $l4
    i32.store offset=568
    local.get $l1
    local.get $l9
    i32.const 1
    i32.add
    i32.store offset=148
    local.get $l1
    local.get $l3
    i32.const 5
    i32.add
    i32.const 6
    i32.div_s
    i32.store offset=152
    local.get $l1
    i32.const 0
    i32.load offset=998568
    i32.store offset=144
    local.get $l1
    i32.const 7
    i32.const 273194
    local.get $l1
    i32.const 144
    i32.add
    call $f214
    local.tee $l2
    i32.store offset=572
    local.get $p0
    i32.const 3
    local.get $l1
    i32.load offset=544
    i32.const 0
    i32.const 1
    call $f218
    local.get $p0
    i32.const 4
    local.get $l1
    i32.load offset=548
    i32.const 0
    i32.const 1
    call $f218
    local.get $p0
    i32.const 5
    local.get $l1
    i32.load offset=552
    i32.const 0
    i32.const 1
    call $f218
    local.get $p0
    i32.const 6
    local.get $l1
    i32.load offset=556
    i32.const 0
    i32.const 1
    call $f218
    local.get $p0
    i32.const 9
    local.get $l1
    i32.load offset=560
    i32.const 0
    i32.const 1
    call $f218
    local.get $p0
    i32.const 10
    local.get $l5
    i32.const 0
    i32.const 1
    call $f218
    local.get $p0
    i32.const 11
    local.get $l4
    i32.const 0
    i32.const 1
    call $f218
    local.get $p0
    i32.const 13
    local.get $l2
    i32.const 0
    i32.const 1
    call $f218
    block $B17
      local.get $p0
      i32.const 92
      i32.add
      local.get $l1
      i32.const 272
      i32.add
      i32.const 4
      call $rm.rm_guest_read_bytes
      br_if $B17
      local.get $l3
      local.get $l6
      local.get $l9
      i32.const 6
      i32.mul
      local.tee $l14
      i32.sub
      local.get $l6
      i32.sub
      i32.add
      local.tee $l5
      i32.const 6
      i32.lt_s
      local.set $l4
      block $B18
        local.get $l1
        i32.load offset=272
        i32.const 9
        i32.lt_u
        br_if $B18
        local.get $p0
        i32.const 31
        i32.const 8
        i32.const 274345
        i32.const 0
        call $f214
        i32.const 0
        i32.const 1
        call $f218
      end
      local.get $l5
      i32.const 6
      local.get $l4
      select
      local.set $l11
      local.get $l14
      local.get $l6
      i32.sub
      local.set $l6
      i32.const 274752
      local.set $l4
      i32.const 9
      local.set $l5
      loop $L19
        local.get $l6
        local.get $l5
        i32.add
        local.set $l2
        block $B20
          block $B21
            local.get $l5
            i32.const -9
            i32.add
            local.tee $l12
            local.get $l14
            i32.add
            i32.const 0
            i32.load offset=3233928
            i32.ge_s
            br_if $B21
            local.get $l14
            local.get $l5
            i32.add
            i32.const 3233927
            i32.add
            i32.load8_u
            i32.const 20
            i32.mul
            local.tee $l10
            i32.load offset=998588
            local.set $l3
            local.get $l10
            i32.load offset=998584
            local.set $l15
            local.get $l10
            i32.load offset=998580
            local.set $l9
            local.get $l10
            i32.load offset=998572
            local.set $l13
            block $B22
              block $B23
                block $B24
                  block $B25
                    block $B26
                      local.get $l10
                      i32.load offset=998576
                      local.tee $l16
                      i32.load offset=20
                      local.tee $l10
                      i32.eqz
                      br_if $B26
                      local.get $l16
                      i32.load
                      local.set $l16
                      br $B25
                    end
                    local.get $l16
                    i32.load
                    local.set $l16
                    local.get $l13
                    i32.load offset=40
                    local.tee $l10
                    i32.eqz
                    br_if $B24
                  end
                  local.get $l16
                  i32.const 6
                  i32.eq
                  br_if $B23
                  local.get $l1
                  local.get $l10
                  i32.store offset=128
                  local.get $l1
                  i32.const 416
                  i32.add
                  i32.const 120
                  i32.const 274181
                  local.get $l1
                  i32.const 128
                  i32.add
                  call $f51
                  local.set $l10
                  br $B22
                end
                local.get $l16
                i32.const 2
                i32.shl
                i32.const 309936
                i32.add
                i32.load
                local.set $l10
              end
              local.get $l1
              local.get $l15
              i32.store offset=116
              local.get $l1
              local.get $l10
              i32.store offset=112
              local.get $l1
              i32.const 416
              i32.add
              i32.const 120
              i32.const 273288
              local.get $l1
              i32.const 112
              i32.add
              call $f51
              local.set $l10
            end
            block $B27
              local.get $l3
              i32.eqz
              br_if $B27
              local.get $l1
              local.get $l3
              i32.store offset=96
              local.get $l1
              i32.const 416
              i32.add
              local.get $l10
              i32.add
              i32.const 120
              local.get $l10
              i32.sub
              i32.const 272334
              local.get $l1
              i32.const 96
              i32.add
              call $f51
              drop
            end
            i32.const 274229
            local.set $l10
            block $B28
              local.get $l13
              i32.load offset=4
              i32.const -1
              i32.gt_s
              br_if $B28
              i32.const 274192
              i32.const 274266
              local.get $l13
              i32.load offset=8
              i32.const 344
              i32.eq
              select
              local.set $l10
            end
            local.get $l1
            local.get $l10
            i32.store offset=80
            local.get $l1
            i32.const 271446
            i32.const 274345
            local.get $l9
            select
            i32.store offset=88
            local.get $l1
            i32.const 263641
            local.get $l1
            i32.const 416
            i32.add
            i32.const 0
            i32.load offset=1003304
            select
            local.get $l1
            i32.const 416
            i32.add
            local.get $l2
            i32.const 9
            i32.eq
            select
            i32.store offset=84
            local.get $l5
            i32.const 274095
            local.get $l1
            i32.const 80
            i32.add
            call $f214
            local.set $l10
            br $B20
          end
          local.get $l5
          i32.const 263582
          i32.const 274345
          local.get $l5
          i32.const 9
          i32.eq
          select
          i32.const 0
          call $f214
          local.set $l10
        end
        local.get $p0
        local.get $l4
        i32.load
        local.get $l10
        local.get $l2
        i32.const 9
        i32.eq
        local.get $l12
        local.get $l11
        i32.lt_s
        call $f218
        local.get $l4
        i32.const 4
        i32.add
        local.set $l4
        local.get $l5
        i32.const 1
        i32.add
        local.tee $l5
        i32.const 15
        i32.ne
        br_if $L19
      end
      block $B29
        i32.const 0
        i32.load8_u offset=1003303
        i32.eqz
        br_if $B29
        local.get $p0
        i32.const 32
        i32.const 8
        i32.const 274345
        i32.const 0
        call $f214
        i32.const 0
        i32.const 0
        call $f218
      end
      block $B30
        block $B31
          i32.const 0
          i32.load offset=1003492
          local.tee $l5
          i32.const 0
          i32.load offset=3233928
          i32.lt_s
          br_if $B31
          i32.const 15
          i32.const 263748
          i32.const 0
          call $f214
          call $f215
          br $B30
        end
        local.get $l1
        local.get $l5
        i32.const 3233936
        i32.add
        i32.load8_u
        i32.const 20
        i32.mul
        local.tee $l5
        i64.load offset=998572 align=4
        local.tee $l17
        i64.store offset=392
        local.get $l1
        local.get $l5
        i64.load offset=998580 align=4
        local.tee $l18
        i64.store offset=400
        local.get $l1
        local.get $l5
        i32.load offset=998588
        i32.store offset=408
        local.get $l17
        i32.wrap_i64
        local.tee $l2
        i32.load offset=36
        local.set $l10
        block $B32
          block $B33
            local.get $l18
            i32.wrap_i64
            local.tee $l5
            i32.eqz
            br_if $B33
            local.get $l1
            local.get $l10
            i32.store offset=64
            local.get $l1
            local.get $l5
            i32.const 65535
            i32.and
            i32.store offset=72
            local.get $l1
            local.get $l5
            i32.const 14
            i32.shr_u
            i32.const 262140
            i32.and
            i32.const 299180
            i32.add
            i32.load
            i32.store offset=68
            local.get $l1
            i32.const 272
            i32.add
            i32.const 120
            i32.const 273293
            local.get $l1
            i32.const 64
            i32.add
            call $f51
            drop
            i32.const 263688
            local.set $l5
            br $B32
          end
          i32.const 264345
          local.set $l12
          block $B34
            i32.const 0
            i32.load offset=998568
            local.tee $l4
            i32.const 1
            i32.lt_s
            br_if $B34
            i32.const 998580
            local.set $l5
            loop $L35
              block $B36
                local.get $l5
                i32.load
                local.get $l7
                i32.ne
                br_if $B36
                local.get $l5
                i32.const -8
                i32.add
                i32.load
                local.get $l2
                i32.ne
                br_if $B36
                i32.const 264329
                local.set $l12
                br $B34
              end
              local.get $l5
              i32.const 20
              i32.add
              local.set $l5
              local.get $l4
              i32.const -1
              i32.add
              local.tee $l4
              br_if $L35
            end
          end
          local.get $l1
          local.get $l12
          i32.store offset=52
          local.get $l1
          local.get $l10
          i32.store offset=48
          local.get $l1
          i32.const 272
          i32.add
          i32.const 120
          i32.const 274177
          local.get $l1
          i32.const 48
          i32.add
          call $f51
          drop
          i32.const 264602
          local.set $l5
          local.get $l1
          i32.load offset=396
          i32.load
          i32.const 94
          i32.ne
          br_if $B32
          i32.const 264540
          i32.const 264602
          local.get $l8
          i32.const 11
          i32.eq
          select
          local.set $l5
        end
        local.get $l1
        local.get $l1
        i64.load offset=392
        i64.store offset=24
        local.get $l1
        local.get $l1
        i64.load offset=400
        i64.store offset=32
        local.get $l1
        local.get $l1
        i32.load offset=408
        i32.store offset=40
        i32.const 0
        i32.load offset=1003304
        local.set $l4
        local.get $l1
        i32.const 416
        i32.add
        local.get $l1
        i32.const 24
        i32.add
        i32.const 1
        call $f53
        i32.const 266908
        local.get $l5
        local.get $l4
        select
        local.set $l4
        i32.const 274229
        local.set $l5
        block $B37
          local.get $l1
          i32.load offset=392
          local.tee $l2
          i32.load offset=4
          i32.const -1
          i32.gt_s
          br_if $B37
          i32.const 274192
          i32.const 274266
          local.get $l2
          i32.load offset=8
          i32.const 344
          i32.eq
          select
          local.set $l5
        end
        local.get $l1
        i32.const 16
        i32.add
        local.get $l4
        i32.store
        local.get $l1
        local.get $l5
        i32.store
        local.get $l1
        i32.const 1003328
        local.get $l1
        i32.const 272
        i32.add
        i32.const 0
        i32.load8_u offset=1003328
        select
        i32.store offset=4
        local.get $l1
        i32.const 263058
        i32.const 274345
        i32.const 0
        i32.load offset=3233928
        i32.const 6
        i32.gt_s
        select
        i32.store offset=12
        local.get $l1
        local.get $l1
        i32.const 416
        i32.add
        i32.store offset=8
        i32.const 15
        i32.const 273764
        local.get $l1
        call $f214
        call $f215
      end
      local.get $l1
      i32.const 736
      i32.add
      global.set $stack_pointer
      return
    end
    i32.const 2
    i32.const 272099
    i32.const 47
    call $rm.rm_log
    unreachable)

  (func $f218 (type $t26) (param $p0 i32) (param $p1 i32) (param $p2 i32) (param $p3 i32) (param $p4 i32)
    (local $l5 i32)
    global.get $stack_pointer
    i32.const 80
    i32.sub
    local.tee $l5
    global.set $stack_pointer
    local.get $l5
    local.get $p2
    i32.store offset=56
    local.get $l5
    local.get $p1
    i32.store offset=48
    local.get $l5
    local.get $p0
    i32.store offset=44
    i32.const 0
    i32.load offset=342204
    local.set $p2
    local.get $l5
    i32.const 1
    i32.store offset=52
    block $B0
      block $B1
        block $B2
          local.get $p2
          i32.const 5696008
          i32.add
          local.get $l5
          i32.const 44
          i32.add
          i32.const 4
          i32.const 0
          i32.const 0
          i32.const 0
          i32.const 0
          local.get $l5
          i32.const 60
          i32.add
          local.get $l5
          i32.const 76
          i32.add
          local.get $l5
          i32.const 64
          i32.add
          call $rm.rm_guest_call_fp
          i32.const 1
          i32.ne
          br_if $B2
          local.get $l5
          local.get $p1
          i32.store offset=32
          local.get $l5
          local.get $p0
          i32.store offset=28
          local.get $l5
          i64.const 0
          i64.store offset=20 align=4
          local.get $l5
          local.get $p3
          i32.store offset=16
          local.get $l5
          local.get $p4
          i32.store offset=12
          i32.const 0
          i32.load offset=342204
          local.set $p1
          local.get $l5
          i32.const 1
          i32.store offset=36
          local.get $p1
          i32.const 5571412
          i32.add
          local.get $l5
          i32.const 12
          i32.add
          i32.const 4
          i32.const 0
          i32.const 0
          i32.const 0
          i32.const 0
          local.get $l5
          i32.const 60
          i32.add
          local.get $l5
          i32.const 76
          i32.add
          local.get $l5
          i32.const 64
          i32.add
          call $rm.rm_guest_call_fp
          i32.const 1
          i32.ne
          br_if $B1
          local.get $l5
          local.get $l5
          i32.load offset=60
          i32.store offset=40
          i32.const 0
          i32.load offset=342204
          i32.const 5695228
          i32.add
          local.get $l5
          i32.const 28
          i32.add
          i32.const 4
          i32.const 0
          i32.const 0
          i32.const 0
          i32.const 0
          local.get $l5
          i32.const 60
          i32.add
          local.get $l5
          i32.const 76
          i32.add
          local.get $l5
          i32.const 64
          i32.add
          call $rm.rm_guest_call_fp
          i32.const 1
          i32.ne
          br_if $B0
          local.get $l5
          i32.const 80
          i32.add
          global.set $stack_pointer
          return
        end
        i32.const 2
        i32.const 272055
        i32.const 43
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
    i32.const 272055
    i32.const 43
    call $rm.rm_log
    unreachable)
