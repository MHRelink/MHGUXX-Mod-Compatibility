;; 点数制-允许免素材 · 帧事件与内部辅助函数
  (func $frame (type $t15) (param $p0 i32)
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
    global.get $stack_pointer
    i32.const 624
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
                              local.get $p0
                              i32.const 1
                              i32.ne
                              br_if $B12
                              local.get $l1
                              i32.const 556
                              i32.add
                              call $f42
                              block $B13
                                block $B14
                                  block $B15
                                    local.get $l1
                                    i32.load offset=560
                                    local.tee $l2
                                    br_if $B15
                                    i32.const -1
                                    local.set $l3
                                    i32.const 0
                                    local.set $l4
                                    i32.const 0
                                    local.set $l5
                                    i32.const 0
                                    local.set $p0
                                    i32.const 0
                                    local.set $l6
                                    i32.const 0
                                    local.set $l7
                                    i32.const 0
                                    local.set $l8
                                    br $B14
                                  end
                                  block $B16
                                    block $B17
                                      block $B18
                                        i32.const 0
                                        i32.load offset=342204
                                        i32.const 25741896
                                        i32.add
                                        local.get $l1
                                        i32.const 160
                                        i32.add
                                        i32.const 4
                                        call $rm.rm_guest_read_bytes
                                        br_if $B18
                                        local.get $l1
                                        i32.load offset=160
                                        i32.const 28
                                        i32.add
                                        local.get $l1
                                        i32.const 160
                                        i32.add
                                        i32.const 4
                                        call $rm.rm_guest_read_bytes
                                        br_if $B17
                                        local.get $l1
                                        i32.load offset=160
                                        local.set $p0
                                        i32.const 0
                                        local.set $l5
                                        local.get $l2
                                        call $f43
                                        local.set $l6
                                        block $B19
                                          local.get $p0
                                          i32.const 8
                                          i32.gt_u
                                          br_if $B19
                                          i32.const 1
                                          local.get $p0
                                          i32.shl
                                          i32.const 356
                                          i32.and
                                          i32.eqz
                                          br_if $B19
                                          local.get $l6
                                          call $f44
                                          local.set $l5
                                        end
                                        local.get $p0
                                        i32.const 5
                                        i32.eq
                                        local.set $l8
                                        local.get $p0
                                        i32.const 2
                                        i32.eq
                                        local.set $l7
                                        local.get $l5
                                        i32.const 16
                                        i32.shr_u
                                        local.tee $l4
                                        i32.const -1
                                        i32.add
                                        local.set $l3
                                        block $B20
                                          local.get $p0
                                          i32.const -2
                                          i32.add
                                          br_table $B20 $B14 $B14 $B20 $B14
                                        end
                                        i32.const 0
                                        i32.load offset=3110324
                                        local.set $l9
                                        block $B21
                                          local.get $l4
                                          i32.const -17
                                          i32.add
                                          local.tee $l10
                                          i32.const 3
                                          i32.lt_u
                                          br_if $B21
                                          local.get $l9
                                          local.get $l2
                                          i32.ne
                                          br_if $B14
                                        end
                                        block $B22
                                          block $B23
                                            local.get $l9
                                            local.get $l2
                                            i32.ne
                                            br_if $B23
                                            i32.const 0
                                            i32.load offset=3110328
                                            local.get $l6
                                            i32.ne
                                            br_if $B23
                                            i32.const 0
                                            local.get $l6
                                            i32.store offset=3110328
                                            i32.const 0
                                            i32.load offset=3110332
                                            local.set $l4
                                            i32.const 0
                                            local.get $l3
                                            i32.store offset=3110332
                                            i32.const 0
                                            local.get $l2
                                            i32.const 0
                                            local.get $l10
                                            i32.const 3
                                            i32.lt_u
                                            select
                                            i32.store offset=3110324
                                            local.get $l4
                                            local.get $l3
                                            i32.ne
                                            br_if $B22
                                            br $B13
                                          end
                                          i32.const 0
                                          local.get $l6
                                          i32.store offset=3110328
                                          i32.const 0
                                          local.get $l3
                                          i32.store offset=3110332
                                          i32.const 0
                                          local.get $l2
                                          i32.const 0
                                          local.get $l10
                                          i32.const 3
                                          i32.lt_u
                                          select
                                          i32.store offset=3110324
                                        end
                                        local.get $l1
                                        local.get $l2
                                        i32.store offset=552
                                        i32.const 0
                                        i32.load offset=342204
                                        i32.const 2554916
                                        i32.add
                                        local.get $l1
                                        i32.const 552
                                        i32.add
                                        i32.const 1
                                        i32.const 0
                                        i32.const 0
                                        i32.const 0
                                        i32.const 0
                                        local.get $l1
                                        i32.const 592
                                        i32.add
                                        local.get $l1
                                        i32.const 568
                                        i32.add
                                        local.get $l1
                                        i32.const 160
                                        i32.add
                                        call $rm.rm_guest_call_fp
                                        i32.const 1
                                        i32.ne
                                        br_if $B16
                                        br $B13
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
                                i32.const 0
                                local.get $l6
                                i32.store offset=3110328
                                i32.const 0
                                local.get $l3
                                i32.store offset=3110332
                                i32.const 0
                                local.get $l2
                                i32.const 0
                                local.get $l4
                                i32.const -17
                                i32.add
                                i32.const 3
                                i32.lt_u
                                select
                                i32.store offset=3110324
                              end
                              block $B24
                                i32.const 0
                                i32.load8_u offset=998564
                                i32.eqz
                                br_if $B24
                                block $B25
                                  block $B26
                                    local.get $p0
                                    i32.const -2
                                    i32.add
                                    br_table $B25 $B26 $B26 $B25 $B26
                                  end
                                  i32.const 0
                                  local.set $l5
                                end
                                i32.const 0
                                local.set $l2
                                local.get $l5
                                local.get $l5
                                i32.const 0
                                local.get $l5
                                i32.const 65535
                                i32.and
                                select
                                local.get $l5
                                i32.const 1114112
                                i32.lt_u
                                select
                                local.set $l5
                                block $B27
                                  block $B28
                                    block $B29
                                      block $B30
                                        block $B31
                                          block $B32
                                            block $B33
                                              block $B34
                                                block $B35
                                                  block $B36
                                                    block $B37
                                                      block $B38
                                                        i32.const 0
                                                        i32.load offset=3233912
                                                        local.tee $l4
                                                        i32.eqz
                                                        br_if $B38
                                                        i32.const 0
                                                        i32.load offset=3233916
                                                        local.set $l9
                                                        i32.const 0
                                                        i64.const 0
                                                        i64.store offset=3233912 align=4
                                                        i32.const 0
                                                        i32.const 0
                                                        i32.store16 offset=3233926
                                                        i32.const 0
                                                        i32.load8_u offset=3233925
                                                        local.set $l11
                                                        i32.const 0
                                                        i32.load8_u offset=3233924
                                                        local.set $l12
                                                        i32.const 0
                                                        i32.const 0
                                                        i32.store16 offset=3233924
                                                        i32.const 0
                                                        i32.load offset=3233920
                                                        local.set $l10
                                                        i32.const 0
                                                        i32.const 0
                                                        i32.store offset=3233920
                                                        block $B39
                                                          block $B40
                                                            block $B41
                                                              local.get $l5
                                                              i32.const 0
                                                              local.get $l7
                                                              select
                                                              local.get $l4
                                                              i32.eq
                                                              br_if $B41
                                                              i32.const 264031
                                                              local.set $l3
                                                              br $B40
                                                            end
                                                            block $B42
                                                              block $B43
                                                                local.get $l9
                                                                i32.eqz
                                                                br_if $B43
                                                                i32.const 0
                                                                local.set $l2
                                                                block $B44
                                                                  i32.const 0
                                                                  i32.load offset=998568
                                                                  i32.const 95
                                                                  i32.le_s
                                                                  br_if $B44
                                                                  i32.const 263531
                                                                  local.set $l3
                                                                  br $B40
                                                                end
                                                                i32.const 0
                                                                local.set $l2
                                                                i32.const 0
                                                                i32.load offset=342204
                                                                i32.const 25788280
                                                                i32.add
                                                                local.get $l1
                                                                i32.const 160
                                                                i32.add
                                                                i32.const 4
                                                                call $rm.rm_guest_read_bytes
                                                                br_if $B36
                                                                i32.const 262856
                                                                local.set $l3
                                                                local.get $l1
                                                                i32.load offset=160
                                                                i32.eqz
                                                                br_if $B40
                                                                i32.const 0
                                                                local.set $l2
                                                                i32.const 0
                                                                i32.load offset=342204
                                                                i32.const 25527480
                                                                i32.add
                                                                local.get $l1
                                                                i32.const 160
                                                                i32.add
                                                                i32.const 4
                                                                call $rm.rm_guest_read_bytes
                                                                br_if $B35
                                                                local.get $l1
                                                                i32.load offset=160
                                                                i32.eqz
                                                                br_if $B40
                                                                i32.const 0
                                                                local.set $l2
                                                                i32.const 0
                                                                i32.load offset=342204
                                                                i32.const 25527352
                                                                i32.add
                                                                local.get $l1
                                                                i32.const 160
                                                                i32.add
                                                                i32.const 4
                                                                call $rm.rm_guest_read_bytes
                                                                br_if $B34
                                                                local.get $l1
                                                                i32.load offset=160
                                                                i32.eqz
                                                                br_if $B40
                                                                i32.const 0
                                                                i32.load offset=342204
                                                                i32.const 25788280
                                                                i32.add
                                                                local.get $l1
                                                                i32.const 160
                                                                i32.add
                                                                i32.const 4
                                                                call $rm.rm_guest_read_bytes
                                                                br_if $B33
                                                                local.get $l1
                                                                i32.load offset=160
                                                                i32.const 36
                                                                i32.add
                                                                local.get $l1
                                                                i32.const 160
                                                                i32.add
                                                                i32.const 4
                                                                call $rm.rm_guest_read_bytes
                                                                br_if $B32
                                                                i32.const 0
                                                                local.set $l2
                                                                block $B45
                                                                  local.get $l1
                                                                  i32.load offset=160
                                                                  local.get $l9
                                                                  i32.load offset=16
                                                                  i32.ge_u
                                                                  br_if $B45
                                                                  i32.const 263095
                                                                  local.set $l3
                                                                  br $B40
                                                                end
                                                                block $B46
                                                                  call $f45
                                                                  local.get $l12
                                                                  i32.xor
                                                                  i32.const 1
                                                                  i32.and
                                                                  i32.eqz
                                                                  br_if $B46
                                                                  i32.const 264059
                                                                  local.set $l3
                                                                  br $B40
                                                                end
                                                                local.get $l1
                                                                i64.const 0
                                                                i64.store offset=600
                                                                local.get $l1
                                                                i64.const 0
                                                                i64.store offset=592
                                                                block $B47
                                                                  local.get $l12
                                                                  i32.const 1
                                                                  i32.and
                                                                  br_if $B47
                                                                  local.get $l1
                                                                  i32.const 592
                                                                  i32.add
                                                                  local.get $l9
                                                                  i32.load offset=8
                                                                  local.get $l9
                                                                  i32.load offset=12
                                                                  call $f46
                                                                  local.get $l1
                                                                  i32.load offset=604
                                                                  local.get $l1
                                                                  i32.load offset=600
                                                                  i32.add
                                                                  local.get $l9
                                                                  i32.load offset=12
                                                                  i32.ge_s
                                                                  br_if $B47
                                                                  i32.const 263108
                                                                  local.set $l3
                                                                  br $B40
                                                                end
                                                                loop $L48
                                                                  i32.const 0
                                                                  i32.load offset=342204
                                                                  i32.const 2607352
                                                                  i32.add
                                                                  local.get $l1
                                                                  i32.const 620
                                                                  i32.add
                                                                  i32.const 0
                                                                  i32.const 0
                                                                  i32.const 0
                                                                  i32.const 0
                                                                  i32.const 0
                                                                  local.get $l1
                                                                  i32.const 616
                                                                  i32.add
                                                                  local.get $l1
                                                                  i32.const 568
                                                                  i32.add
                                                                  local.get $l1
                                                                  i32.const 160
                                                                  i32.add
                                                                  call $rm.rm_guest_call_fp
                                                                  i32.const 1
                                                                  i32.ne
                                                                  br_if $B31
                                                                  local.get $l1
                                                                  i32.load offset=616
                                                                  local.tee $l4
                                                                  i32.const 65499
                                                                  i32.gt_u
                                                                  br_if $L48
                                                                end
                                                                local.get $l4
                                                                i32.const 65535
                                                                i32.and
                                                                i32.const 100
                                                                i32.rem_u
                                                                local.set $l7
                                                                local.get $l9
                                                                i32.load offset=16
                                                                local.set $l10
                                                                block $B49
                                                                  block $B50
                                                                    block $B51
                                                                      block $B52
                                                                        local.get $l9
                                                                        i32.load offset=28
                                                                        i32.eqz
                                                                        br_if $B52
                                                                        local.get $l7
                                                                        i32.const 50
                                                                        i32.lt_u
                                                                        br_if $B52
                                                                        local.get $l9
                                                                        i32.const 28
                                                                        i32.add
                                                                        local.get $l7
                                                                        i32.const 74
                                                                        i32.gt_u
                                                                        i32.const 2
                                                                        i32.shl
                                                                        i32.add
                                                                        i32.load
                                                                        local.set $l3
                                                                        i32.const -10560
                                                                        local.set $l4
                                                                        block $B53
                                                                          block $B54
                                                                            block $B55
                                                                              block $B56
                                                                                loop $L57
                                                                                  local.get $l4
                                                                                  i32.const 309936
                                                                                  i32.add
                                                                                  i32.load
                                                                                  local.get $l3
                                                                                  i32.eq
                                                                                  br_if $B56
                                                                                  local.get $l4
                                                                                  i32.const 310176
                                                                                  i32.add
                                                                                  i32.load
                                                                                  local.get $l3
                                                                                  i32.eq
                                                                                  br_if $B53
                                                                                  local.get $l4
                                                                                  i32.const 310416
                                                                                  i32.add
                                                                                  i32.load
                                                                                  local.get $l3
                                                                                  i32.eq
                                                                                  br_if $B54
                                                                                  local.get $l4
                                                                                  i32.const 310656
                                                                                  i32.add
                                                                                  i32.load
                                                                                  local.get $l3
                                                                                  i32.eq
                                                                                  br_if $B55
                                                                                  local.get $l4
                                                                                  i32.const 960
                                                                                  i32.add
                                                                                  local.tee $l4
                                                                                  i32.eqz
                                                                                  br_if $B51
                                                                                  br $L57
                                                                                end
                                                                              end
                                                                              local.get $l4
                                                                              i32.const 309936
                                                                              i32.add
                                                                              local.set $l9
                                                                              br $B52
                                                                            end
                                                                            local.get $l4
                                                                            i32.const 310656
                                                                            i32.add
                                                                            local.set $l9
                                                                            br $B52
                                                                          end
                                                                          local.get $l4
                                                                          i32.const 310416
                                                                          i32.add
                                                                          local.set $l9
                                                                          br $B52
                                                                        end
                                                                        local.get $l4
                                                                        i32.const 310176
                                                                        i32.add
                                                                        local.set $l9
                                                                      end
                                                                      local.get $l9
                                                                      i32.load offset=52
                                                                      local.get $l7
                                                                      i32.const 1
                                                                      i32.add
                                                                      local.tee $l4
                                                                      i32.lt_s
                                                                      br_if $B50
                                                                      local.get $l9
                                                                      i32.const 48
                                                                      i32.add
                                                                      local.set $l2
                                                                      br $B49
                                                                    end
                                                                    i32.const 2
                                                                    i32.const 268564
                                                                    i32.const 16
                                                                    call $rm.rm_log
                                                                    unreachable
                                                                  end
                                                                  block $B58
                                                                    local.get $l9
                                                                    i32.load offset=76
                                                                    local.get $l4
                                                                    i32.lt_s
                                                                    br_if $B58
                                                                    local.get $l9
                                                                    i32.const 72
                                                                    i32.add
                                                                    local.set $l2
                                                                    br $B49
                                                                  end
                                                                  block $B59
                                                                    local.get $l9
                                                                    i32.load offset=100
                                                                    local.get $l4
                                                                    i32.lt_s
                                                                    br_if $B59
                                                                    local.get $l9
                                                                    i32.const 96
                                                                    i32.add
                                                                    local.set $l2
                                                                    br $B49
                                                                  end
                                                                  block $B60
                                                                    local.get $l9
                                                                    i32.load offset=124
                                                                    local.get $l4
                                                                    i32.lt_s
                                                                    br_if $B60
                                                                    local.get $l9
                                                                    i32.const 120
                                                                    i32.add
                                                                    local.set $l2
                                                                    br $B49
                                                                  end
                                                                  block $B61
                                                                    local.get $l9
                                                                    i32.load offset=148
                                                                    local.get $l4
                                                                    i32.lt_s
                                                                    br_if $B61
                                                                    local.get $l9
                                                                    i32.const 144
                                                                    i32.add
                                                                    local.set $l2
                                                                    br $B49
                                                                  end
                                                                  block $B62
                                                                    local.get $l9
                                                                    i32.load offset=172
                                                                    local.get $l4
                                                                    i32.lt_s
                                                                    br_if $B62
                                                                    local.get $l9
                                                                    i32.const 168
                                                                    i32.add
                                                                    local.set $l2
                                                                    br $B49
                                                                  end
                                                                  block $B63
                                                                    local.get $l9
                                                                    i32.load offset=196
                                                                    local.get $l4
                                                                    i32.lt_s
                                                                    br_if $B63
                                                                    local.get $l9
                                                                    i32.const 192
                                                                    i32.add
                                                                    local.set $l2
                                                                    br $B49
                                                                  end
                                                                  local.get $l9
                                                                  i32.load offset=220
                                                                  local.get $l4
                                                                  i32.lt_s
                                                                  br_if $B42
                                                                  local.get $l9
                                                                  i32.const 216
                                                                  i32.add
                                                                  local.set $l2
                                                                end
                                                                local.get $l1
                                                                i32.const 0
                                                                i32.store offset=576
                                                                local.get $l1
                                                                local.get $l9
                                                                i32.store offset=568
                                                                local.get $l1
                                                                local.get $l2
                                                                i32.store offset=572
                                                                block $B64
                                                                  local.get $l2
                                                                  i32.load offset=12
                                                                  local.tee $l4
                                                                  local.get $l2
                                                                  i32.load offset=8
                                                                  local.tee $l3
                                                                  i32.eq
                                                                  br_if $B64
                                                                  local.get $l4
                                                                  local.get $l3
                                                                  i32.sub
                                                                  i32.const 1
                                                                  i32.add
                                                                  local.set $l2
                                                                  loop $L65
                                                                    i32.const 0
                                                                    i32.load offset=342204
                                                                    i32.const 2607352
                                                                    i32.add
                                                                    local.get $l1
                                                                    i32.const 620
                                                                    i32.add
                                                                    i32.const 0
                                                                    i32.const 0
                                                                    i32.const 0
                                                                    i32.const 0
                                                                    i32.const 0
                                                                    local.get $l1
                                                                    i32.const 612
                                                                    i32.add
                                                                    local.get $l1
                                                                    i32.const 616
                                                                    i32.add
                                                                    local.get $l1
                                                                    i32.const 160
                                                                    i32.add
                                                                    call $rm.rm_guest_call_fp
                                                                    i32.const 1
                                                                    i32.ne
                                                                    br_if $B30
                                                                    local.get $l1
                                                                    i32.load offset=612
                                                                    local.tee $l4
                                                                    i32.const 65536
                                                                    i32.const 65536
                                                                    local.get $l2
                                                                    i32.rem_u
                                                                    i32.sub
                                                                    i32.ge_u
                                                                    br_if $L65
                                                                  end
                                                                  local.get $l4
                                                                  local.get $l2
                                                                  i32.rem_u
                                                                  local.get $l3
                                                                  i32.add
                                                                  local.set $l3
                                                                end
                                                                local.get $l1
                                                                local.get $l3
                                                                i32.store offset=580
                                                                block $B66
                                                                  local.get $l9
                                                                  i32.load offset=24
                                                                  local.tee $l2
                                                                  local.get $l9
                                                                  i32.load offset=20
                                                                  local.tee $l3
                                                                  i32.eq
                                                                  br_if $B66
                                                                  local.get $l2
                                                                  local.get $l3
                                                                  i32.sub
                                                                  i32.const 1
                                                                  i32.add
                                                                  local.set $l2
                                                                  loop $L67
                                                                    i32.const 0
                                                                    i32.load offset=342204
                                                                    i32.const 2607352
                                                                    i32.add
                                                                    local.get $l1
                                                                    i32.const 620
                                                                    i32.add
                                                                    i32.const 0
                                                                    i32.const 0
                                                                    i32.const 0
                                                                    i32.const 0
                                                                    i32.const 0
                                                                    local.get $l1
                                                                    i32.const 612
                                                                    i32.add
                                                                    local.get $l1
                                                                    i32.const 616
                                                                    i32.add
                                                                    local.get $l1
                                                                    i32.const 160
                                                                    i32.add
                                                                    call $rm.rm_guest_call_fp
                                                                    i32.const 1
                                                                    i32.ne
                                                                    br_if $B29
                                                                    local.get $l1
                                                                    i32.load offset=612
                                                                    local.tee $l4
                                                                    i32.const 65536
                                                                    i32.const 65536
                                                                    local.get $l2
                                                                    i32.rem_u
                                                                    i32.sub
                                                                    i32.ge_u
                                                                    br_if $L67
                                                                  end
                                                                  local.get $l4
                                                                  local.get $l2
                                                                  i32.rem_u
                                                                  local.get $l3
                                                                  i32.add
                                                                  local.set $l3
                                                                end
                                                                local.get $l1
                                                                local.get $l3
                                                                i32.store offset=584
                                                                i32.const 0
                                                                local.set $l2
                                                                local.get $l1
                                                                i32.const 592
                                                                i32.add
                                                                local.get $l12
                                                                i32.const -1
                                                                i32.xor
                                                                i32.const 1
                                                                i32.and
                                                                i32.const 0
                                                                i32.const 0
                                                                local.get $l10
                                                                call $f47
                                                                br_if $B39
                                                                i32.const 264282
                                                                local.set $l3
                                                                br $B40
                                                              end
                                                              i32.const 0
                                                              local.set $l2
                                                              i32.const 263566
                                                              local.set $l3
                                                              local.get $l10
                                                              i32.const 0
                                                              i32.lt_s
                                                              br_if $B40
                                                              i32.const 0
                                                              local.set $l2
                                                              local.get $l10
                                                              i32.const 0
                                                              i32.load offset=998568
                                                              local.tee $l7
                                                              i32.ge_s
                                                              br_if $B40
                                                              local.get $l10
                                                              i32.const 20
                                                              i32.mul
                                                              local.tee $l3
                                                              i32.const 998572
                                                              i32.add
                                                              local.set $l9
                                                              local.get $l3
                                                              i32.load offset=998580
                                                              local.set $l3
                                                              block $B68
                                                                local.get $l11
                                                                i32.const 1
                                                                i32.and
                                                                i32.eqz
                                                                br_if $B68
                                                                block $B69
                                                                  local.get $l3
                                                                  i32.eqz
                                                                  br_if $B69
                                                                  i32.const 263012
                                                                  local.set $l3
                                                                  br $B40
                                                                end
                                                                i32.const 0
                                                                local.set $l2
                                                                i32.const 0
                                                                local.get $l7
                                                                i32.const -1
                                                                i32.add
                                                                local.tee $l4
                                                                i32.store offset=998568
                                                                block $B70
                                                                  local.get $l4
                                                                  local.get $l10
                                                                  i32.sub
                                                                  i32.const 20
                                                                  i32.mul
                                                                  local.tee $l4
                                                                  i32.eqz
                                                                  br_if $B70
                                                                  local.get $l9
                                                                  local.get $l9
                                                                  i32.const 20
                                                                  i32.add
                                                                  local.get $l4
                                                                  memory.copy
                                                                end
                                                                call $f48
                                                                i32.const 264530
                                                                local.set $l3
                                                                br $B40
                                                              end
                                                              block $B71
                                                                local.get $l3
                                                                i32.eqz
                                                                br_if $B71
                                                                local.get $l9
                                                                i32.const 0
                                                                i32.store offset=8
                                                                i32.const 1
                                                                local.set $l2
                                                                i32.const 263002
                                                                local.set $l3
                                                                br $B40
                                                              end
                                                              local.get $l1
                                                              local.get $l9
                                                              i32.load offset=16
                                                              i32.store offset=104
                                                              local.get $l1
                                                              local.get $l9
                                                              i64.load offset=8 align=4
                                                              i64.store offset=96
                                                              local.get $l1
                                                              local.get $l9
                                                              i64.load align=4
                                                              i64.store offset=88
                                                              block $B72
                                                                local.get $l1
                                                                i32.const 88
                                                                i32.add
                                                                local.get $l4
                                                                call $f49
                                                                br_if $B72
                                                                i32.const 263439
                                                                local.set $l3
                                                                br $B40
                                                              end
                                                              local.get $l9
                                                              i32.load
                                                              local.set $l10
                                                              i32.const 998580
                                                              local.set $l3
                                                              loop $L73
                                                                block $B74
                                                                  local.get $l3
                                                                  i32.load
                                                                  local.get $l4
                                                                  i32.ne
                                                                  br_if $B74
                                                                  local.get $l3
                                                                  i32.const -8
                                                                  i32.add
                                                                  i32.load
                                                                  local.get $l10
                                                                  i32.ne
                                                                  br_if $B74
                                                                  i32.const 264413
                                                                  local.set $l3
                                                                  br $B40
                                                                end
                                                                local.get $l3
                                                                i32.const 20
                                                                i32.add
                                                                local.set $l3
                                                                local.get $l7
                                                                i32.const -1
                                                                i32.add
                                                                local.tee $l7
                                                                br_if $L73
                                                              end
                                                              local.get $l1
                                                              i32.const 160
                                                              i32.add
                                                              local.get $l4
                                                              call $f50
                                                              block $B75
                                                                local.get $l1
                                                                i32.load offset=160
                                                                i32.const 2
                                                                i32.le_s
                                                                br_if $B75
                                                                i32.const 263547
                                                                local.set $l3
                                                                br $B40
                                                              end
                                                              local.get $l9
                                                              local.get $l4
                                                              i32.store offset=8
                                                              i32.const 1
                                                              local.set $l2
                                                              i32.const 263675
                                                              local.set $l3
                                                              br $B40
                                                            end
                                                            i32.const 264310
                                                            local.set $l3
                                                          end
                                                          local.get $l1
                                                          local.get $l3
                                                          i32.store offset=80
                                                          i32.const 1003328
                                                          i32.const 160
                                                          i32.const 274181
                                                          local.get $l1
                                                          i32.const 80
                                                          i32.add
                                                          call $f51
                                                          drop
                                                          local.get $l1
                                                          i32.const 1003328
                                                          i32.store offset=64
                                                          i32.const 274099
                                                          local.get $l1
                                                          i32.const 64
                                                          i32.add
                                                          call $f52
                                                          local.get $l5
                                                          i32.eqz
                                                          br_if $B37
                                                          i32.const 1
                                                          local.set $l4
                                                          local.get $l2
                                                          br_if $B27
                                                          br $B28
                                                        end
                                                        i32.const 0
                                                        i32.const 0
                                                        i32.load offset=998568
                                                        local.tee $l2
                                                        i32.const 1
                                                        i32.add
                                                        i32.store offset=998568
                                                        i32.const 0
                                                        local.get $l2
                                                        i32.store offset=1003492
                                                        local.get $l2
                                                        i32.const 20
                                                        i32.mul
                                                        local.tee $l2
                                                        i32.const 998588
                                                        i32.add
                                                        local.get $l1
                                                        i32.load offset=584
                                                        i32.store
                                                        local.get $l2
                                                        i32.const 998580
                                                        i32.add
                                                        local.get $l1
                                                        i64.load offset=576 align=4
                                                        i64.store align=4
                                                        local.get $l2
                                                        i32.const 998572
                                                        i32.add
                                                        local.get $l1
                                                        i64.load offset=568 align=4
                                                        i64.store align=4
                                                        local.get $l9
                                                        i32.load offset=40
                                                        local.set $l2
                                                        local.get $l1
                                                        local.get $l1
                                                        i32.load offset=584
                                                        i32.store offset=152
                                                        local.get $l1
                                                        local.get $l1
                                                        i64.load offset=576 align=4
                                                        i64.store offset=144
                                                        local.get $l1
                                                        local.get $l1
                                                        i64.load offset=568 align=4
                                                        i64.store offset=136
                                                        local.get $l1
                                                        i32.const 160
                                                        i32.add
                                                        local.get $l1
                                                        i32.const 136
                                                        i32.add
                                                        local.get $l2
                                                        i32.eqz
                                                        call $f53
                                                        local.get $l1
                                                        local.get $l1
                                                        i32.const 160
                                                        i32.add
                                                        i32.store offset=128
                                                        i32.const 1003328
                                                        i32.const 160
                                                        i32.const 273739
                                                        local.get $l1
                                                        i32.const 128
                                                        i32.add
                                                        call $f51
                                                        drop
                                                        local.get $l1
                                                        i32.const 1003328
                                                        i32.store offset=112
                                                        i32.const 274099
                                                        local.get $l1
                                                        i32.const 112
                                                        i32.add
                                                        call $f52
                                                      end
                                                      local.get $l5
                                                      br_if $B28
                                                    end
                                                    i32.const 0
                                                    i32.load offset=3233900
                                                    i32.eqz
                                                    br_if $B24
                                                    i32.const 1003104
                                                    call $f54
                                                    i32.const 1003176
                                                    call $f54
                                                    i32.const 0
                                                    i32.const 0
                                                    i32.store offset=1003096
                                                    block $B76
                                                      i32.const 0
                                                      i32.load offset=3234032
                                                      local.tee $p0
                                                      i32.const 1
                                                      i32.lt_s
                                                      br_if $B76
                                                      local.get $p0
                                                      call $rm.rm_ui_panel_remove
                                                      drop
                                                    end
                                                    i32.const 0
                                                    i32.const -1
                                                    i32.store offset=1003092
                                                    i32.const 0
                                                    i32.const 0
                                                    i32.store offset=3234032
                                                    i32.const 1002932
                                                    i32.const 0
                                                    i32.const 160
                                                    memory.fill
                                                    i32.const 0
                                                    i32.const 0
                                                    i32.store offset=1002928
                                                    i32.const 1000496
                                                    i32.const 0
                                                    i32.const 2432
                                                    memory.fill
                                                    i32.const 0
                                                    i32.const -1
                                                    i32.store offset=1000600
                                                    i32.const 0
                                                    i32.const -2
                                                    i32.store offset=1000560
                                                    i32.const 0
                                                    i64.const -4571364728013586432
                                                    i64.store offset=1000544
                                                    i32.const 0
                                                    i64.const -4571364728013586432
                                                    i64.store offset=1000536
                                                    i32.const 0
                                                    i32.const 0
                                                    i32.store offset=3233900
                                                    br $B24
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
                                  i32.const 0
                                  local.set $l4
                                  i32.const 0
                                  i32.load offset=3233888
                                  local.tee $l2
                                  local.get $l1
                                  i32.load offset=556
                                  i32.ne
                                  br_if $B27
                                  i32.const 0
                                  local.set $l4
                                  i32.const 0
                                  i32.load offset=3233892
                                  local.tee $l3
                                  local.get $l1
                                  i32.load offset=560
                                  i32.ne
                                  br_if $B27
                                  i32.const 0
                                  i32.load offset=3233896
                                  local.get $p0
                                  i32.ne
                                  br_if $B27
                                  i32.const 0
                                  i32.load offset=3233900
                                  local.get $l5
                                  i32.ne
                                  br_if $B27
                                  i32.const 0
                                  i32.load offset=3233904
                                  local.get $l6
                                  i32.ne
                                  br_if $B27
                                  i32.const 0
                                  local.set $p0
                                  i32.const 0
                                  i32.load8_u offset=3233909
                                  i32.const 1
                                  i32.ne
                                  br_if $B24
                                  block $B77
                                    local.get $l2
                                    i32.const 24446032
                                    call $f55
                                    i32.eqz
                                    br_if $B77
                                    local.get $l2
                                    call $f56
                                    local.set $p0
                                  end
                                  i32.const 0
                                  i32.load8_u offset=3233908
                                  local.get $p0
                                  i32.eq
                                  br_if $B24
                                  i32.const 0
                                  local.get $p0
                                  i32.store8 offset=3233908
                                  local.get $l1
                                  local.get $l3
                                  i32.store offset=160
                                  i32.const 2554916
                                  local.get $l1
                                  i32.const 160
                                  i32.add
                                  i32.const 1
                                  call $f57
                                  drop
                                  br $B24
                                end
                                local.get $l1
                                i32.const 160
                                i32.add
                                local.get $l5
                                call $f50
                                i32.const 1003104
                                call $f54
                                i32.const 1003176
                                call $f54
                                i32.const 0
                                i32.const 0
                                i32.store offset=1003096
                                block $B78
                                  i32.const 0
                                  i32.load offset=3234032
                                  local.tee $l2
                                  i32.const 1
                                  i32.lt_s
                                  br_if $B78
                                  local.get $l2
                                  call $rm.rm_ui_panel_remove
                                  drop
                                end
                                i32.const 0
                                i32.const -1
                                i32.store offset=1003092
                                i32.const 0
                                i32.const 0
                                i32.store offset=3234032
                                i32.const 1002932
                                i32.const 0
                                i32.const 160
                                memory.fill
                                i32.const 0
                                i32.const 0
                                i32.store offset=1002928
                                i32.const 1000496
                                i32.const 0
                                i32.const 2432
                                memory.fill
                                i32.const 0
                                i32.const -1
                                i32.store offset=1000600
                                i32.const 0
                                i32.const -2
                                i32.store offset=1000560
                                i32.const 0
                                i64.const -4571364728013586432
                                i64.store offset=1000544
                                i32.const 0
                                i64.const -4571364728013586432
                                i64.store offset=1000536
                                i32.const 0
                                local.get $p0
                                i32.store offset=3233896
                                i32.const 0
                                local.get $l5
                                i32.store offset=3233900
                                i32.const 0
                                local.get $l6
                                i32.store offset=3233904
                                i32.const 0
                                local.get $l1
                                i32.load offset=556
                                local.tee $l7
                                i32.store offset=3233888
                                i32.const 0
                                local.get $l1
                                i32.load offset=560
                                local.tee $l3
                                i32.store offset=3233892
                                block $B79
                                  local.get $l8
                                  local.get $l1
                                  i32.load8_u offset=316
                                  i32.and
                                  i32.const 1
                                  i32.ne
                                  br_if $B79
                                  i32.const 0
                                  local.get $l5
                                  i32.store offset=1003096
                                end
                                block $B80
                                  local.get $l8
                                  local.get $l1
                                  i32.load8_u offset=317
                                  i32.and
                                  i32.const 1
                                  i32.ne
                                  br_if $B80
                                  i32.const 0
                                  local.get $l5
                                  i32.const 16
                                  i32.shr_u
                                  i32.const -1
                                  i32.add
                                  local.tee $l2
                                  i32.store offset=1003092
                                  i32.const 0
                                  i32.const 0
                                  i32.store offset=3234032
                                  i32.const 1002932
                                  local.get $l1
                                  i32.const 160
                                  i32.add
                                  i32.const 160
                                  memory.copy
                                  i32.const 0
                                  i32.const 0
                                  local.get $l5
                                  i32.const 1
                                  local.get $l2
                                  i32.shl
                                  i32.const 122912
                                  i32.and
                                  select
                                  i32.const 0
                                  local.get $l5
                                  i32.const 1245184
                                  i32.lt_u
                                  select
                                  local.tee $l2
                                  i32.store offset=1002928
                                  i32.const 1000496
                                  i32.const 0
                                  i32.const 2432
                                  memory.fill
                                  i32.const 0
                                  i32.const -1
                                  i32.store offset=1000600
                                  i32.const 0
                                  i32.const -2
                                  i32.store offset=1000560
                                  i32.const 0
                                  i64.const -4571364728013586432
                                  i64.store offset=1000544
                                  i32.const 0
                                  i64.const -4571364728013586432
                                  i64.store offset=1000536
                                  local.get $l2
                                  i32.eqz
                                  br_if $B80
                                  block $B81
                                    i32.const 0
                                    i32.load offset=1003008
                                    local.tee $l2
                                    br_if $B81
                                    i32.const 0
                                    i32.load offset=1003000
                                    br_if $B81
                                    i32.const 0
                                    i32.load offset=1003024
                                    br_if $B81
                                    i32.const 0
                                    i32.load offset=1003028
                                    i32.eqz
                                    br_if $B80
                                  end
                                  i32.const 0
                                  i32.const 263588
                                  i32.const 6
                                  i32.const 267530
                                  i32.const 10
                                  i32.const 0
                                  i32.const 1
                                  f64.const 0x1.ap+4 (;=26;)
                                  f64.const 0x1.36p+7 (;=155;)
                                  i32.const 1
                                  f64.const 0x1.b4p+7 (;=218;)
                                  i32.const 62
                                  i32.const 42
                                  local.get $l2
                                  select
                                  f64.convert_i32_u
                                  call $rm.rm_ui_panel_ex
                                  local.tee $l2
                                  i32.store offset=3234032
                                  local.get $l2
                                  i32.const 0
                                  i32.gt_s
                                  br_if $B80
                                  i32.const 2
                                  i32.const 270066
                                  i32.const 24
                                  call $rm.rm_log
                                end
                                i32.const 0
                                local.get $l1
                                i32.load offset=196
                                local.tee $l6
                                i32.const 0
                                i32.gt_s
                                i32.store8 offset=3233909
                                i32.const 0
                                local.set $l2
                                block $B82
                                  local.get $l6
                                  i32.const 1
                                  i32.lt_s
                                  br_if $B82
                                  i32.const 0
                                  local.set $l2
                                  local.get $l7
                                  i32.const 24446032
                                  call $f55
                                  i32.eqz
                                  br_if $B82
                                  local.get $l7
                                  call $f56
                                  local.set $l2
                                end
                                i32.const 0
                                local.get $l2
                                i32.store8 offset=3233908
                                local.get $l4
                                local.get $l1
                                i32.load offset=160
                                local.tee $l2
                                i32.const 0
                                i32.ne
                                i32.or
                                i32.const 1
                                i32.ne
                                br_if $B24
                                local.get $l1
                                local.get $l3
                                i32.store offset=612
                                i32.const 0
                                i32.load offset=342204
                                i32.const 2554916
                                i32.add
                                local.get $l1
                                i32.const 612
                                i32.add
                                i32.const 1
                                i32.const 0
                                i32.const 0
                                i32.const 0
                                i32.const 0
                                local.get $l1
                                i32.const 616
                                i32.add
                                local.get $l1
                                i32.const 592
                                i32.add
                                local.get $l1
                                i32.const 568
                                i32.add
                                call $rm.rm_guest_call_fp
                                i32.const 1
                                i32.ne
                                br_if $B11
                                local.get $l3
                                i32.const 830
                                i32.add
                                local.get $l1
                                i32.const 568
                                i32.add
                                i32.const 2
                                call $rm.rm_guest_read_bytes
                                br_if $B10
                                local.get $l1
                                local.get $p0
                                i32.store offset=48
                                local.get $l1
                                local.get $l5
                                i32.store offset=52
                                local.get $l1
                                local.get $l2
                                i32.store offset=56
                                local.get $l1
                                local.get $l1
                                i32.load16_s offset=568
                                i32.store offset=60
                                i32.const 272711
                                local.get $l1
                                i32.const 48
                                i32.add
                                call $f52
                              end
                              i32.const 0
                              i32.load offset=342204
                              i32.const 25741896
                              i32.add
                              local.get $l1
                              i32.const 160
                              i32.add
                              i32.const 4
                              call $rm.rm_guest_read_bytes
                              br_if $B9
                              local.get $l1
                              i32.load offset=160
                              local.tee $p0
                              i32.eqz
                              br_if $B12
                              local.get $p0
                              i32.const 28
                              i32.add
                              local.get $l1
                              i32.const 160
                              i32.add
                              i32.const 4
                              call $rm.rm_guest_read_bytes
                              br_if $B8
                              block $B83
                                local.get $l1
                                i32.load offset=160
                                local.tee $p0
                                i32.const -2
                                i32.add
                                i32.const 2
                                i32.gt_u
                                br_if $B83
                                i32.const 0
                                i32.load offset=341964
                                i32.eqz
                                br_if $B83
                                local.get $l1
                                i32.const 160
                                i32.add
                                call $f42
                                block $B84
                                  local.get $l1
                                  i32.load offset=164
                                  local.tee $l5
                                  i32.const 0
                                  i32.load offset=341956
                                  i32.ne
                                  br_if $B84
                                  local.get $l1
                                  i32.load offset=168
                                  i32.const 0
                                  i32.load offset=341960
                                  i32.ne
                                  br_if $B84
                                  i32.const 0
                                  i32.load offset=341972
                                  local.set $l2
                                  i32.const 0
                                  i32.load offset=341968
                                  local.set $l6
                                  i32.const 341952
                                  i32.const 0
                                  i32.const 248
                                  memory.fill
                                  local.get $l2
                                  local.get $l6
                                  i32.or
                                  i32.eqz
                                  br_if $B83
                                  local.get $l1
                                  local.get $l5
                                  i32.store offset=548
                                  i32.const 2554916
                                  local.get $l1
                                  i32.const 548
                                  i32.add
                                  i32.const 1
                                  call $f57
                                  drop
                                  br $B83
                                end
                                i32.const 341952
                                i32.const 0
                                i32.const 248
                                memory.fill
                              end
                              local.get $p0
                              i32.const 8
                              i32.gt_u
                              br_if $B12
                              i32.const 1
                              local.get $p0
                              i32.shl
                              i32.const 352
                              i32.and
                              i32.eqz
                              br_if $B12
                              i32.const 0
                              i32.load offset=342204
                              i32.const 25734544
                              i32.add
                              local.get $l1
                              i32.const 160
                              i32.add
                              i32.const 4
                              call $rm.rm_guest_read_bytes
                              br_if $B7
                              local.get $l1
                              i32.load offset=160
                              local.set $p0
                              i32.const 0
                              i32.load offset=342204
                              i32.const 25527480
                              i32.add
                              local.get $l1
                              i32.const 160
                              i32.add
                              i32.const 4
                              call $rm.rm_guest_read_bytes
                              br_if $B6
                              local.get $p0
                              i32.eqz
                              br_if $B12
                              local.get $l1
                              i32.load offset=160
                              local.tee $l5
                              i32.eqz
                              br_if $B12
                              local.get $p0
                              i32.const 80
                              i32.add
                              local.get $l1
                              i32.const 160
                              i32.add
                              i32.const 1
                              call $rm.rm_guest_read_bytes
                              br_if $B5
                              local.get $l1
                              i32.load8_u offset=160
                              i32.const 2
                              i32.ne
                              br_if $B12
                              local.get $p0
                              i32.const 164
                              i32.add
                              local.get $l1
                              i32.const 160
                              i32.add
                              i32.const 4
                              call $rm.rm_guest_read_bytes
                              br_if $B4
                              local.get $l1
                              i32.load offset=160
                              local.tee $l2
                              i32.eqz
                              br_if $B12
                              local.get $l2
                              i32.const 8
                              i32.add
                              local.get $l1
                              i32.const 160
                              i32.add
                              i32.const 4
                              call $rm.rm_guest_read_bytes
                              br_if $B3
                              local.get $l1
                              i32.load offset=160
                              local.tee $l9
                              i32.eqz
                              br_if $B12
                              local.get $l1
                              i32.const 568
                              i32.add
                              call $f42
                              local.get $l1
                              i32.load offset=568
                              local.tee $l10
                              i32.eqz
                              br_if $B12
                              block $B85
                                local.get $l9
                                i32.const 0
                                i32.load offset=341964
                                i32.eq
                                br_if $B85
                                local.get $l1
                                i32.const 160
                                i32.add
                                i32.const 0
                                i32.const 380
                                memory.fill
                                local.get $l1
                                i32.load offset=576
                                local.tee $l4
                                i32.const 928
                                i32.add
                                local.get $l1
                                i32.const 592
                                i32.add
                                i32.const 2
                                call $rm.rm_guest_read_bytes
                                br_if $B2
                                block $B86
                                  local.get $l1
                                  i32.load16_u offset=592
                                  local.tee $l2
                                  i32.eqz
                                  br_if $B86
                                  local.get $l4
                                  i32.const 6
                                  i32.add
                                  local.get $l1
                                  i32.const 592
                                  i32.add
                                  i32.const 2
                                  call $rm.rm_guest_read_bytes
                                  br_if $B1
                                  local.get $l1
                                  i32.load16_u offset=592
                                  local.set $l6
                                  local.get $l4
                                  i32.const 15
                                  i32.add
                                  local.get $l1
                                  i32.const 592
                                  i32.add
                                  i32.const 1
                                  call $rm.rm_guest_read_bytes
                                  br_if $B0
                                  local.get $l1
                                  i32.const 274345
                                  i32.store offset=32
                                  local.get $l1
                                  local.get $l6
                                  i32.store offset=36
                                  local.get $l1
                                  local.get $l1
                                  i32.load8_s offset=592
                                  i32.store offset=40
                                  local.get $l1
                                  local.get $l2
                                  i32.store offset=44
                                  local.get $l1
                                  i32.const 160
                                  i32.add
                                  i32.const 380
                                  i32.const 272394
                                  local.get $l1
                                  i32.const 32
                                  i32.add
                                  call $f51
                                  local.tee $l2
                                  i32.const 349
                                  i32.gt_s
                                  br_if $B86
                                  local.get $l4
                                  i32.const 27
                                  i32.add
                                  local.set $l6
                                  local.get $l4
                                  i32.const 930
                                  i32.add
                                  local.set $l4
                                  i32.const 1
                                  local.set $l3
                                  loop $L87
                                    local.get $l4
                                    local.get $l1
                                    i32.const 592
                                    i32.add
                                    i32.const 2
                                    call $rm.rm_guest_read_bytes
                                    br_if $B2
                                    local.get $l1
                                    i32.load16_u offset=592
                                    local.tee $l8
                                    i32.eqz
                                    br_if $B86
                                    local.get $l6
                                    i32.const -9
                                    i32.add
                                    local.get $l1
                                    i32.const 592
                                    i32.add
                                    i32.const 2
                                    call $rm.rm_guest_read_bytes
                                    br_if $B1
                                    local.get $l1
                                    i32.load16_u offset=592
                                    local.set $l7
                                    local.get $l6
                                    local.get $l1
                                    i32.const 592
                                    i32.add
                                    i32.const 1
                                    call $rm.rm_guest_read_bytes
                                    br_if $B0
                                    local.get $l1
                                    i32.const 274303
                                    i32.store offset=16
                                    local.get $l1
                                    local.get $l7
                                    i32.store offset=20
                                    local.get $l1
                                    local.get $l1
                                    i32.load8_s offset=592
                                    i32.store offset=24
                                    local.get $l1
                                    local.get $l8
                                    i32.store offset=28
                                    local.get $l1
                                    i32.const 160
                                    i32.add
                                    local.get $l2
                                    i32.add
                                    i32.const 380
                                    local.get $l2
                                    i32.sub
                                    i32.const 272394
                                    local.get $l1
                                    i32.const 16
                                    i32.add
                                    call $f51
                                    local.set $l8
                                    local.get $l3
                                    i32.const 28
                                    i32.gt_u
                                    br_if $B86
                                    local.get $l6
                                    i32.const 12
                                    i32.add
                                    local.set $l6
                                    local.get $l4
                                    i32.const 2
                                    i32.add
                                    local.set $l4
                                    local.get $l3
                                    i32.const 1
                                    i32.add
                                    local.set $l3
                                    local.get $l8
                                    local.get $l2
                                    i32.add
                                    local.tee $l2
                                    i32.const 350
                                    i32.lt_s
                                    br_if $L87
                                  end
                                end
                                local.get $l1
                                local.get $l9
                                i32.store
                                local.get $l1
                                local.get $l1
                                i32.const 160
                                i32.add
                                i32.store offset=4
                                i32.const 271160
                                local.get $l1
                                call $f52
                                i32.const 341952
                                i32.const 0
                                i32.const 248
                                memory.fill
                                i32.const 3110336
                                i32.const 0
                                i32.const 123520
                                memory.fill
                                i32.const 0
                                i32.const -1
                                i32.store offset=341988
                                local.get $l5
                                call $f58
                                local.set $l5
                                i32.const 0
                                local.get $l9
                                i32.store offset=341964
                                i32.const 0
                                local.get $l5
                                i32.store offset=341968
                              end
                              i32.const 1
                              local.set $l2
                              local.get $l1
                              i32.load offset=572
                              local.set $l5
                              block $B88
                                local.get $l10
                                i32.const 0
                                i32.load offset=341952
                                i32.ne
                                br_if $B88
                                local.get $l5
                                i32.const 0
                                i32.load offset=341956
                                i32.ne
                                br_if $B88
                                local.get $l1
                                i32.load offset=576
                                i32.const 0
                                i32.load offset=341960
                                i32.ne
                                local.set $l2
                              end
                              i32.const 0
                              local.get $l1
                              i32.load offset=576
                              i32.store offset=341960
                              i32.const 0
                              local.get $l1
                              i64.load offset=568 align=4
                              i64.store offset=341952
                              local.get $l5
                              call $f59
                              local.set $l5
                              block $B89
                                block $B90
                                  i32.const 0
                                  i32.load offset=341976
                                  i32.eqz
                                  br_if $B90
                                  local.get $l5
                                  i32.const -16
                                  i32.add
                                  i32.const 2
                                  i32.gt_u
                                  br_if $B89
                                end
                                i32.const 0
                                local.get $l5
                                i32.const 1
                                i32.add
                                i32.store offset=341976
                              end
                              block $B91
                                i32.const 0
                                i32.load offset=341968
                                i32.const 16201
                                i32.ne
                                br_if $B91
                                local.get $l10
                                call $f60
                                i32.eqz
                                br_if $B91
                                local.get $l10
                                i32.const 5296
                                i32.add
                                local.tee $l5
                                call $f61
                                f32.const 0x1p+0 (;=1;)
                                f32.ne
                                br_if $B91
                                local.get $l5
                                f32.const 0x1.8p+0 (;=1.5;)
                                call $f62
                              end
                              local.get $p0
                              local.get $l2
                              call $f63
                            end
                            local.get $l1
                            i32.const 624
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

  (func $f42 (type $t15) (param $p0 i32)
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
          block $B3
            block $B4
              block $B5
                block $B6
                  i32.const 0
                  i32.load offset=342204
                  i32.const 25713496
                  i32.add
                  local.get $l1
                  i32.const 12
                  i32.add
                  i32.const 4
                  call $rm.rm_guest_read_bytes
                  br_if $B6
                  local.get $l1
                  i32.load offset=12
                  local.set $l2
                  i32.const 0
                  i32.load offset=342204
                  i32.const 25741896
                  i32.add
                  local.get $l1
                  i32.const 12
                  i32.add
                  i32.const 4
                  call $rm.rm_guest_read_bytes
                  br_if $B5
                  local.get $l1
                  i32.load offset=12
                  local.set $l3
                  local.get $p0
                  i32.const 0
                  i32.store offset=8
                  local.get $p0
                  i64.const 0
                  i64.store align=4
                  block $B7
                    local.get $l2
                    i32.eqz
                    br_if $B7
                    local.get $l3
                    i32.eqz
                    br_if $B7
                    local.get $l2
                    i32.const 40028
                    i32.add
                    local.get $l1
                    i32.const 12
                    i32.add
                    i32.const 1
                    call $rm.rm_guest_read_bytes
                    br_if $B4
                    local.get $l1
                    i32.load8_u offset=12
                    br_if $B7
                    local.get $l3
                    i32.const 48
                    i32.add
                    local.get $l1
                    i32.const 12
                    i32.add
                    i32.const 4
                    call $rm.rm_guest_read_bytes
                    br_if $B3
                    local.get $l1
                    i32.load offset=12
                    local.tee $l3
                    i32.const 3
                    i32.gt_u
                    br_if $B7
                    local.get $l2
                    local.get $l3
                    i32.const 2
                    i32.shl
                    i32.add
                    i32.const 28
                    i32.add
                    local.get $l1
                    i32.const 12
                    i32.add
                    i32.const 4
                    call $rm.rm_guest_read_bytes
                    br_if $B2
                    local.get $l1
                    i32.load offset=12
                    local.tee $l2
                    i32.eqz
                    br_if $B7
                    local.get $l2
                    i32.const 5068
                    i32.add
                    local.get $l1
                    i32.const 12
                    i32.add
                    i32.const 4
                    call $rm.rm_guest_read_bytes
                    br_if $B1
                    local.get $l1
                    i32.load offset=12
                    i32.const 1
                    i32.and
                    i32.eqz
                    br_if $B7
                    local.get $l2
                    i32.const 5060
                    i32.add
                    local.get $l1
                    i32.const 12
                    i32.add
                    i32.const 4
                    call $rm.rm_guest_read_bytes
                    br_if $B0
                    local.get $l1
                    i32.load offset=12
                    local.tee $l3
                    i32.eqz
                    br_if $B7
                    local.get $l3
                    i32.const 332
                    i32.add
                    call $f65
                    i32.const 15
                    i32.eq
                    br_if $B7
                    local.get $l3
                    i32.const 396
                    i32.add
                    local.tee $l4
                    call $f65
                    i32.eqz
                    br_if $B7
                    local.get $p0
                    local.get $l4
                    call $f65
                    i32.store offset=8
                    local.get $p0
                    local.get $l3
                    i32.store offset=4
                    local.get $p0
                    local.get $l2
                    i32.store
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
    i32.const 272099
    i32.const 47
    call $rm.rm_log
    unreachable)

  (func $f43 (type $t3) (param $p0 i32) (result i32)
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
            local.get $p0
            i32.const 332
            i32.add
            local.get $l1
            i32.const 4
            i32.add
            i32.const 4
            call $rm.rm_guest_read_bytes
            br_if $B3
            i32.const 0
            local.set $l2
            block $B4
              local.get $l1
              i32.load offset=4
              local.tee $l3
              i32.const 14
              i32.gt_u
              br_if $B4
              local.get $l3
              i32.const 5
              i32.eq
              br_if $B4
              local.get $p0
              i32.const 1236
              i32.add
              local.get $l1
              i32.const 11
              i32.add
              i32.const 1
              call $rm.rm_guest_read_bytes
              br_if $B2
              local.get $l3
              local.get $l1
              i32.load8_u offset=11
              i32.ne
              br_if $B4
              local.get $p0
              i32.const 28
              i32.add
              local.get $l1
              i32.const 12
              i32.add
              i32.const 2
              call $rm.rm_guest_read_bytes
              br_if $B1
              local.get $l3
              i32.const 7
              i32.add
              local.get $l1
              i32.load16_u offset=12
              i32.const 31
              i32.and
              i32.ne
              br_if $B4
              local.get $p0
              i32.const 30
              i32.add
              local.get $l1
              i32.const 14
              i32.add
              i32.const 2
              call $rm.rm_guest_read_bytes
              br_if $B0
              local.get $l3
              i32.const 16
              i32.shl
              local.get $l1
              i32.load16_u offset=14
              i32.or
              i32.const 65536
              i32.add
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

  (func $f44 (type $t3) (param $p0 i32) (result i32)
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
          i32.const 0
          i32.load offset=3233864
          local.tee $l2
          i32.eqz
          br_if $B2
          local.get $l2
          i32.const 0
          i32.load offset=3233880
          i32.const 0
          i32.const 0
          i32.const 0
          i32.const 0
          i32.const 0
          i32.const 0
          i32.const 0
          call $rm.rm_guest_exec
          local.tee $l2
          i32.const 15
          i32.lt_u
          br_if $B2
          i32.const 1245184
          local.set $p0
          local.get $l2
          i32.const 65554
          i32.eq
          br_if $B2
          i32.const 0
          local.set $p0
          block $B3
            local.get $l2
            i32.const 16
            i32.shl
            i32.const 65536
            i32.add
            local.tee $l3
            i32.const 0
            local.get $l2
            i32.const -2
            i32.and
            local.tee $l4
            i32.const 65552
            i32.eq
            select
            local.tee $l5
            br_if $B3
            local.get $l4
            i32.const 65752
            i32.ne
            br_if $B2
            i32.const 0
            i32.load8_u offset=3233876
            i32.const 1
            i32.and
            i32.eqz
            br_if $B2
          end
          block $B4
            i32.const 0
            i32.load offset=3233864
            i32.const 0
            i32.load offset=3233884
            i32.const 0
            i32.load offset=3233872
            i32.const 0
            i32.const 0
            i32.const 0
            i32.const 0
            i32.const 0
            i32.const 0
            call $rm.rm_guest_exec
            i32.const 1
            i32.eq
            br_if $B4
            local.get $l5
            local.set $p0
            br $B2
          end
          i32.const 0
          i32.load offset=3233872
          local.get $l1
          i32.const 8
          i32.add
          i32.const 4
          call $rm.rm_guest_read_bytes
          br_if $B1
          block $B5
            local.get $l1
            i32.load offset=8
            br_if $B5
            local.get $l5
            local.set $p0
            br $B2
          end
          i32.const 0
          i32.load offset=3233872
          i32.const 4
          i32.add
          local.get $l1
          i32.const 14
          i32.add
          i32.const 2
          call $rm.rm_guest_read_bytes
          br_if $B0
          local.get $l1
          i32.load16_u offset=14
          local.set $l4
          block $B6
            local.get $l5
            br_if $B6
            local.get $l2
            i32.const 65535
            i32.and
            local.set $l5
            i32.const 0
            local.set $p0
            block $B7
              local.get $l2
              i32.const 65534
              i32.and
              i32.const 216
              i32.ne
              br_if $B7
              i32.const 0
              i32.load8_u offset=3233876
              i32.const 1
              i32.and
              i32.eqz
              br_if $B7
              local.get $l5
              i32.const 52000
              i32.or
              local.get $l4
              i32.ne
              br_if $B2
              local.get $l5
              i32.const -200
              i32.add
              local.set $l5
            end
            local.get $l5
            i32.const 17
            i32.gt_u
            br_if $B2
            local.get $l5
            i32.const 16
            i32.shl
            i32.const 65536
            i32.add
            local.set $l3
          end
          local.get $l3
          local.get $l4
          i32.const 0
          local.get $l4
          i32.const 255
          i32.gt_u
          select
          i32.or
          local.set $p0
        end
        local.get $l1
        i32.const 16
        i32.add
        global.set $stack_pointer
        local.get $p0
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

  (func $f45 (type $t8) (result i32)
    (local $l0 i32)
    (local $l1 i32)
    global.get $stack_pointer
    i32.const 256
    i32.sub
    local.tee $l0
    global.set $stack_pointer
    block $B0
      block $B1
        block $B2
          i32.const 0
          i32.load offset=342204
          i32.const 5570240
          i32.add
          local.get $l0
          i32.const 4
          call $rm.rm_guest_read_bytes
          br_if $B2
          i32.const 1
          local.set $l1
          block $B3
            local.get $l0
            i32.load
            i32.const -528482299
            i32.ne
            br_if $B3
            i32.const 0
            i32.load offset=342204
            i32.const 5570348
            i32.add
            local.get $l0
            i32.const 256
            call $rm.rm_guest_read_bytes
            br_if $B1
            local.get $l0
            i32.const 256
            call $f238
            i32.const -1864627298
            i32.ne
            br_if $B3
            i32.const 0
            i32.load offset=342204
            i32.const 7331612
            i32.add
            local.get $l0
            i32.const 120
            call $rm.rm_guest_read_bytes
            br_if $B0
            local.get $l0
            i32.const 120
            call $f238
            i32.const 535882571
            i32.ne
            local.set $l1
          end
          local.get $l0
          i32.const 256
          i32.add
          global.set $stack_pointer
          local.get $l1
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
    unreachable)

  (func $f46 (type $t2) (param $p0 i32) (param $p1 i32) (param $p2 i32)
    (local $l3 i32)
    global.get $stack_pointer
    i32.const 48
    i32.sub
    local.tee $l3
    global.set $stack_pointer
    local.get $p0
    local.get $p2
    i32.store offset=4
    local.get $p0
    local.get $p1
    i32.store
    block $B0
      block $B1
        block $B2
          block $B3
            i32.const 0
            i32.load offset=342204
            i32.const 25527480
            i32.add
            local.get $l3
            i32.const 32
            i32.add
            i32.const 4
            call $rm.rm_guest_read_bytes
            br_if $B3
            local.get $l3
            local.get $p1
            i32.store offset=24
            local.get $l3
            local.get $l3
            i32.load offset=32
            i32.store offset=20
            i32.const 0
            i32.load offset=342204
            i32.const 1688092
            i32.add
            local.get $l3
            i32.const 20
            i32.add
            i32.const 2
            i32.const 0
            i32.const 0
            i32.const 0
            i32.const 0
            local.get $l3
            i32.const 28
            i32.add
            local.get $l3
            i32.const 44
            i32.add
            local.get $l3
            i32.const 32
            i32.add
            call $rm.rm_guest_call_fp
            i32.const 1
            i32.ne
            br_if $B2
            local.get $p0
            local.get $l3
            i32.load offset=28
            i32.store offset=8
            i32.const 0
            i32.load offset=342204
            i32.const 25527352
            i32.add
            local.get $l3
            i32.const 32
            i32.add
            i32.const 4
            call $rm.rm_guest_read_bytes
            br_if $B1
            local.get $l3
            local.get $p1
            i32.store offset=16
            local.get $l3
            local.get $l3
            i32.load offset=32
            i32.store offset=12
            i32.const 0
            i32.load offset=342204
            i32.const 1675336
            i32.add
            local.get $l3
            i32.const 12
            i32.add
            i32.const 2
            i32.const 0
            i32.const 0
            i32.const 0
            i32.const 0
            local.get $l3
            i32.const 28
            i32.add
            local.get $l3
            i32.const 44
            i32.add
            local.get $l3
            i32.const 32
            i32.add
            call $rm.rm_guest_call_fp
            i32.const 1
            i32.ne
            br_if $B0
            local.get $p0
            local.get $l3
            i32.load offset=28
            i32.store offset=12
            local.get $l3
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
    i32.const 272055
    i32.const 43
    call $rm.rm_log
    unreachable)

  (func $f47 (type $t11) (param $p0 i32) (param $p1 i32) (param $p2 i32) (param $p3 i32) (param $p4 i32) (result i32)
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
    (local $l18 i32)
    (local $l19 i32)
    (local $l20 i32)
    (local $l21 i32)
    (local $l22 i32)
    (local $l23 i32)
    (local $l24 i32)
    (local $l25 i32)
    (local $l26 i32)
    global.get $stack_pointer
    i32.const 18624
    i32.sub
    local.tee $l5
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
                                block $B14
                                  block $B15
                                    block $B16
                                      i32.const 0
                                      i32.load offset=342204
                                      i32.const 25527480
                                      i32.add
                                      local.get $l5
                                      i32.const 9280
                                      i32.add
                                      i32.const 4
                                      call $rm.rm_guest_read_bytes
                                      br_if $B16
                                      local.get $l5
                                      i32.load offset=9280
                                      local.set $l6
                                      i32.const 0
                                      i32.load offset=342204
                                      i32.const 25527352
                                      i32.add
                                      local.get $l5
                                      i32.const 9280
                                      i32.add
                                      i32.const 4
                                      call $rm.rm_guest_read_bytes
                                      br_if $B15
                                      i32.const 0
                                      local.set $l7
                                      local.get $l5
                                      i32.load offset=9280
                                      local.set $l8
                                      i32.const 0
                                      i32.load offset=342204
                                      i32.const 25788280
                                      i32.add
                                      local.get $l5
                                      i32.const 9280
                                      i32.add
                                      i32.const 4
                                      call $rm.rm_guest_read_bytes
                                      br_if $B14
                                      local.get $l6
                                      i32.eqz
                                      br_if $B6
                                      local.get $l8
                                      i32.eqz
                                      br_if $B6
                                      local.get $l5
                                      i32.load offset=9280
                                      local.set $l9
                                      block $B17
                                        block $B18
                                          local.get $p4
                                          br_if $B18
                                          i32.const 0
                                          local.set $l10
                                          br $B17
                                        end
                                        i32.const 0
                                        local.set $l7
                                        local.get $l9
                                        i32.eqz
                                        br_if $B6
                                        local.get $l9
                                        i32.const 36
                                        i32.add
                                        local.tee $l11
                                        local.get $l5
                                        i32.const 9280
                                        i32.add
                                        i32.const 4
                                        call $rm.rm_guest_read_bytes
                                        br_if $B13
                                        local.get $l5
                                        i32.load offset=9280
                                        local.get $p4
                                        i32.lt_u
                                        br_if $B6
                                        local.get $l11
                                        local.get $l5
                                        i32.const 9280
                                        i32.add
                                        i32.const 4
                                        call $rm.rm_guest_read_bytes
                                        br_if $B12
                                        local.get $l5
                                        i32.load offset=9280
                                        local.set $l10
                                      end
                                      local.get $l6
                                      i32.const 26
                                      i32.add
                                      local.tee $l12
                                      local.get $l5
                                      i32.const 18480
                                      i32.add
                                      i32.const 128
                                      call $rm.rm_guest_read_bytes
                                      br_if $B11
                                      local.get $l8
                                      i32.const 26
                                      i32.add
                                      local.tee $l13
                                      local.get $l5
                                      i32.const 9280
                                      i32.add
                                      i32.const 4096
                                      call $rm.rm_guest_read_bytes
                                      br_if $B10
                                      local.get $l8
                                      i32.const 4122
                                      i32.add
                                      local.tee $l14
                                      local.get $l5
                                      i32.const 9280
                                      i32.add
                                      i32.const 4096
                                      i32.add
                                      local.tee $l15
                                      i32.const 4096
                                      call $rm.rm_guest_read_bytes
                                      br_if $B10
                                      local.get $l8
                                      i32.const 8218
                                      i32.add
                                      local.tee $l16
                                      local.get $l5
                                      i32.const 17472
                                      i32.add
                                      local.tee $l17
                                      i32.const 1008
                                      call $rm.rm_guest_read_bytes
                                      br_if $B10
                                      i32.const 0
                                      local.set $l18
                                      block $B19
                                        local.get $p2
                                        i32.eqz
                                        br_if $B19
                                        local.get $l5
                                        i32.const 9264
                                        i32.add
                                        local.get $p2
                                        i32.const 1
                                        call $f46
                                        local.get $l5
                                        i64.const 1
                                        i64.store offset=9256 align=4
                                        local.get $l5
                                        local.get $p2
                                        i32.store offset=9252
                                        local.get $l5
                                        local.get $l8
                                        local.get $l6
                                        local.get $p3
                                        select
                                        i32.store offset=9248
                                        i32.const 0
                                        local.set $l19
                                        local.get $l5
                                        i32.load offset=9276
                                        local.set $l18
                                        local.get $l5
                                        i32.load offset=9272
                                        local.set $l11
                                        i32.const 0
                                        i32.load offset=342204
                                        i32.const 1675484
                                        i32.const 1685500
                                        local.get $p3
                                        select
                                        i32.add
                                        local.get $l5
                                        i32.const 9248
                                        i32.add
                                        i32.const 4
                                        i32.const 0
                                        i32.const 0
                                        i32.const 0
                                        i32.const 0
                                        local.get $l5
                                        i32.const 18616
                                        i32.add
                                        local.get $l5
                                        i32.const 18620
                                        i32.add
                                        local.get $l5
                                        i32.const 9264
                                        i32.add
                                        call $rm.rm_guest_call_fp
                                        i32.const 1
                                        i32.ne
                                        br_if $B9
                                        local.get $l5
                                        i32.const 9264
                                        i32.add
                                        local.get $p2
                                        i32.const 1
                                        call $f46
                                        local.get $l5
                                        i32.load offset=9272
                                        local.get $l11
                                        local.get $p3
                                        i32.eqz
                                        i32.add
                                        i32.ne
                                        br_if $B9
                                        local.get $l5
                                        i32.load offset=9276
                                        local.get $l18
                                        local.get $p3
                                        i32.const 2
                                        i32.eq
                                        i32.add
                                        i32.ne
                                        br_if $B9
                                      end
                                      i32.const 1
                                      local.set $l7
                                      block $B20
                                        local.get $p1
                                        i32.const 1
                                        i32.lt_s
                                        br_if $B20
                                        local.get $p2
                                        i32.const -3501
                                        i32.add
                                        i32.const -170
                                        i32.lt_u
                                        local.get $p4
                                        i32.const 0
                                        i32.ne
                                        i32.and
                                        local.set $l20
                                        local.get $p0
                                        local.set $l11
                                        local.get $p1
                                        local.set $l21
                                        loop $L21
                                          local.get $l11
                                          i32.const 8
                                          i32.add
                                          i32.load
                                          local.tee $l22
                                          local.get $l11
                                          i32.const 4
                                          i32.add
                                          i32.load
                                          local.tee $l23
                                          local.get $l22
                                          local.get $l23
                                          i32.lt_s
                                          select
                                          local.set $l24
                                          local.get $l11
                                          i32.const 12
                                          i32.add
                                          i32.load
                                          local.set $l25
                                          local.get $l11
                                          i32.load
                                          local.set $l26
                                          block $B22
                                            block $B23
                                              local.get $l20
                                              i32.eqz
                                              br_if $B23
                                              local.get $l5
                                              local.get $l23
                                              i32.store offset=9244
                                              local.get $l5
                                              local.get $l26
                                              i32.store offset=9240
                                              i32.const 0
                                              local.set $l19
                                              i32.const 0
                                              i32.load offset=342204
                                              i32.const 5570432
                                              i32.add
                                              local.get $l5
                                              i32.const 9240
                                              i32.add
                                              i32.const 2
                                              i32.const 0
                                              i32.const 0
                                              i32.const 0
                                              i32.const 0
                                              local.get $l5
                                              i32.const 18616
                                              i32.add
                                              local.get $l5
                                              i32.const 18620
                                              i32.add
                                              local.get $l5
                                              i32.const 9264
                                              i32.add
                                              call $rm.rm_guest_call_fp
                                              i32.const 1
                                              i32.eq
                                              br_if $B22
                                              br $B8
                                            end
                                            block $B24
                                              local.get $l24
                                              i32.eqz
                                              br_if $B24
                                              i32.const 0
                                              local.set $l19
                                              local.get $l5
                                              i32.const 0
                                              i32.store offset=9236
                                              local.get $l5
                                              local.get $l26
                                              i32.store offset=9228
                                              local.get $l5
                                              local.get $l6
                                              i32.store offset=9224
                                              local.get $l5
                                              i32.const 0
                                              local.get $l24
                                              i32.sub
                                              i32.store offset=9232
                                              i32.const 0
                                              i32.load offset=342204
                                              i32.const 1685500
                                              i32.add
                                              local.get $l5
                                              i32.const 9224
                                              i32.add
                                              i32.const 4
                                              i32.const 0
                                              i32.const 0
                                              i32.const 0
                                              i32.const 0
                                              local.get $l5
                                              i32.const 18616
                                              i32.add
                                              local.get $l5
                                              i32.const 18620
                                              i32.add
                                              local.get $l5
                                              i32.const 9264
                                              i32.add
                                              call $rm.rm_guest_call_fp
                                              i32.const 1
                                              i32.ne
                                              br_if $B9
                                            end
                                            local.get $l22
                                            local.get $l23
                                            i32.ge_s
                                            br_if $B22
                                            local.get $l5
                                            local.get $l26
                                            i32.store offset=9216
                                            local.get $l5
                                            local.get $l8
                                            i32.store offset=9212
                                            local.get $l5
                                            local.get $l23
                                            local.get $l24
                                            i32.sub
                                            i32.store offset=9220
                                            i32.const 0
                                            local.set $l19
                                            i32.const 0
                                            i32.load offset=342204
                                            i32.const 1676724
                                            i32.add
                                            local.get $l5
                                            i32.const 9212
                                            i32.add
                                            i32.const 3
                                            i32.const 0
                                            i32.const 0
                                            i32.const 0
                                            i32.const 0
                                            local.get $l5
                                            i32.const 18616
                                            i32.add
                                            local.get $l5
                                            i32.const 18620
                                            i32.add
                                            local.get $l5
                                            i32.const 9264
                                            i32.add
                                            call $rm.rm_guest_call_fp
                                            i32.const 1
                                            i32.ne
                                            br_if $B9
                                          end
                                          local.get $l5
                                          i32.const 9264
                                          i32.add
                                          local.get $l26
                                          i32.const 0
                                          call $f46
                                          block $B25
                                            block $B26
                                              local.get $l5
                                              i32.load offset=9272
                                              local.tee $l26
                                              local.get $l22
                                              local.get $l24
                                              i32.sub
                                              i32.ne
                                              br_if $B26
                                              local.get $l5
                                              i32.load offset=9276
                                              local.get $l24
                                              local.get $l23
                                              i32.sub
                                              local.get $l25
                                              i32.add
                                              i32.eq
                                              br_if $B25
                                            end
                                            i32.const 0
                                            local.set $l19
                                            local.get $l20
                                            local.get $l26
                                            local.get $l22
                                            i32.eq
                                            i32.and
                                            i32.const 1
                                            i32.ne
                                            br_if $B9
                                            local.get $l5
                                            i32.load offset=9276
                                            local.get $l25
                                            i32.eq
                                            local.set $l19
                                            br $B9
                                          end
                                          local.get $l11
                                          i32.const 16
                                          i32.add
                                          local.set $l11
                                          local.get $l21
                                          i32.const -1
                                          i32.add
                                          local.tee $l21
                                          br_if $L21
                                        end
                                      end
                                      local.get $p4
                                      i32.eqz
                                      br_if $B6
                                      local.get $l5
                                      local.get $l9
                                      i32.store offset=9204
                                      i32.const 0
                                      local.set $l19
                                      local.get $l5
                                      i32.const 0
                                      local.get $p4
                                      i32.sub
                                      i32.store offset=9208
                                      i32.const 1
                                      local.set $l7
                                      i32.const 0
                                      i32.load offset=342204
                                      i32.const 5386576
                                      i32.add
                                      local.get $l5
                                      i32.const 9204
                                      i32.add
                                      i32.const 2
                                      i32.const 0
                                      i32.const 0
                                      i32.const 0
                                      i32.const 0
                                      local.get $l5
                                      i32.const 18616
                                      i32.add
                                      local.get $l5
                                      i32.const 18620
                                      i32.add
                                      local.get $l5
                                      i32.const 9264
                                      i32.add
                                      call $rm.rm_guest_call_fp
                                      i32.const 1
                                      i32.ne
                                      br_if $B8
                                      local.get $l9
                                      i32.const 36
                                      i32.add
                                      call $f65
                                      local.get $l10
                                      local.get $p4
                                      i32.sub
                                      i32.eq
                                      br_if $B6
                                      br $B8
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
                      local.get $p4
                      i32.eqz
                      br_if $B7
                    end
                    local.get $l9
                    i32.const 36
                    i32.add
                    local.tee $l11
                    local.get $l5
                    i32.const 9264
                    i32.add
                    i32.const 4
                    call $rm.rm_guest_read_bytes
                    br_if $B5
                    local.get $l5
                    i32.load offset=9264
                    local.get $l10
                    i32.eq
                    br_if $B7
                    local.get $l5
                    local.get $l10
                    i32.store offset=9264
                    local.get $l11
                    local.get $l5
                    i32.const 9264
                    i32.add
                    i32.const 4
                    call $rm.rm_guest_write_bytes
                    br_if $B4
                  end
                  local.get $l12
                  local.get $l5
                  i32.const 18480
                  i32.add
                  i32.const 128
                  call $rm.rm_guest_write_bytes
                  br_if $B3
                  local.get $l13
                  local.get $l5
                  i32.const 9280
                  i32.add
                  i32.const 4096
                  call $rm.rm_guest_write_bytes
                  br_if $B2
                  local.get $l14
                  local.get $l15
                  i32.const 4096
                  call $rm.rm_guest_write_bytes
                  br_if $B2
                  local.get $l16
                  local.get $l17
                  i32.const 1008
                  call $rm.rm_guest_write_bytes
                  br_if $B2
                  local.get $l12
                  local.get $l5
                  i32.const 128
                  call $rm.rm_guest_read_bytes
                  br_if $B0
                  i32.const 0
                  local.set $l11
                  block $B27
                    loop $L28
                      block $B29
                        local.get $l5
                        i32.const 18480
                        i32.add
                        local.get $l11
                        i32.add
                        local.tee $l8
                        i32.load8_u
                        local.get $l5
                        local.get $l11
                        i32.add
                        local.tee $l7
                        i32.load8_u
                        i32.eq
                        br_if $B29
                        i32.const 1
                        local.set $l23
                        br $B27
                      end
                      i32.const 1
                      local.set $l23
                      local.get $l8
                      i32.const 1
                      i32.add
                      i32.load8_u
                      local.get $l7
                      i32.const 1
                      i32.add
                      i32.load8_u
                      i32.ne
                      br_if $B27
                      local.get $l8
                      i32.const 2
                      i32.add
                      i32.load8_u
                      local.get $l7
                      i32.const 2
                      i32.add
                      i32.load8_u
                      i32.ne
                      br_if $B27
                      local.get $l8
                      i32.const 3
                      i32.add
                      i32.load8_u
                      local.get $l7
                      i32.const 3
                      i32.add
                      i32.load8_u
                      i32.ne
                      br_if $B27
                      local.get $l11
                      i32.const 4
                      i32.add
                      local.tee $l11
                      i32.const 128
                      i32.ne
                      br_if $L28
                    end
                    i32.const 0
                    local.set $l23
                  end
                  local.get $l13
                  local.get $l5
                  i32.const 4096
                  call $rm.rm_guest_read_bytes
                  br_if $B1
                  local.get $l14
                  local.get $l5
                  i32.const 4096
                  i32.add
                  i32.const 4096
                  call $rm.rm_guest_read_bytes
                  br_if $B1
                  local.get $l16
                  local.get $l5
                  i32.const 8192
                  i32.add
                  i32.const 1008
                  call $rm.rm_guest_read_bytes
                  br_if $B1
                  i32.const 0
                  local.set $l7
                  block $B30
                    loop $L31
                      i32.const 1
                      local.set $l6
                      local.get $l5
                      i32.const 9280
                      i32.add
                      local.get $l7
                      i32.add
                      local.tee $l11
                      i32.load8_u
                      local.get $l5
                      local.get $l7
                      i32.add
                      local.tee $l8
                      i32.load8_u
                      i32.ne
                      br_if $B30
                      local.get $l11
                      i32.const 1
                      i32.add
                      i32.load8_u
                      local.get $l8
                      i32.const 1
                      i32.add
                      i32.load8_u
                      i32.ne
                      br_if $B30
                      local.get $l11
                      i32.const 2
                      i32.add
                      i32.load8_u
                      local.get $l8
                      i32.const 2
                      i32.add
                      i32.load8_u
                      i32.ne
                      br_if $B30
                      local.get $l11
                      i32.const 3
                      i32.add
                      i32.load8_u
                      local.get $l8
                      i32.const 3
                      i32.add
                      i32.load8_u
                      i32.ne
                      br_if $B30
                      local.get $l11
                      i32.const 4
                      i32.add
                      i32.load8_u
                      local.get $l8
                      i32.const 4
                      i32.add
                      i32.load8_u
                      i32.ne
                      br_if $B30
                      local.get $l7
                      i32.const 5
                      i32.add
                      local.tee $l7
                      i32.const 9200
                      i32.ne
                      br_if $L31
                    end
                    local.get $l23
                    local.set $l6
                  end
                  block $B32
                    block $B33
                      local.get $p2
                      br_if $B33
                      local.get $l6
                      i32.eqz
                      local.set $l8
                      br $B32
                    end
                    local.get $l6
                    i32.eqz
                    local.get $p2
                    local.get $l18
                    call $f242
                    i32.and
                    local.set $l8
                  end
                  block $B34
                    local.get $p1
                    i32.const 1
                    i32.lt_s
                    br_if $B34
                    loop $L35
                      local.get $p0
                      i32.load
                      local.get $p0
                      i32.const 12
                      i32.add
                      local.tee $l23
                      i32.load
                      call $f242
                      local.set $l7
                      i32.const 0
                      local.set $l11
                      local.get $l5
                      i32.const 9264
                      i32.add
                      local.get $p0
                      i32.load
                      i32.const 0
                      call $f46
                      local.get $l8
                      local.get $l7
                      i32.and
                      local.set $l8
                      block $B36
                        local.get $l5
                        i32.load offset=9272
                        local.get $p0
                        i32.const 8
                        i32.add
                        i32.load
                        i32.ne
                        br_if $B36
                        local.get $l5
                        i32.load offset=9276
                        local.get $l23
                        i32.load
                        i32.eq
                        local.set $l11
                      end
                      local.get $p0
                      i32.const 16
                      i32.add
                      local.set $p0
                      local.get $l8
                      local.get $l11
                      i32.and
                      local.set $l8
                      local.get $p1
                      i32.const -1
                      i32.add
                      local.tee $p1
                      br_if $L35
                    end
                  end
                  block $B37
                    local.get $l8
                    br_if $B37
                    i32.const 262849
                    i32.const 6
                    i32.const 266064
                    i32.const 51
                    call $rm.rm_notify
                    i32.const 0
                    local.set $l7
                    br $B6
                  end
                  i32.const 0
                  local.set $l7
                  local.get $l19
                  i32.eqz
                  br_if $B6
                  i32.const 0
                  i32.const 0
                  local.get $p2
                  local.get $p3
                  local.get $p4
                  call $f47
                  local.set $l7
                end
                local.get $l5
                i32.const 18624
                i32.add
                global.set $stack_pointer
                local.get $l7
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
    unreachable)

  (func $f48 (type $t16)
    (local $l0 i32)
    (local $l1 i32)
    (local $l2 i32)
    (local $l3 i32)
    (local $l4 i32)
    (local $l5 i32)
    (local $l6 i32)
    i32.const 0
    i32.const 0
    i32.store offset=3233928
    block $B0
      block $B1
        i32.const 0
        i32.load offset=998568
        local.tee $l0
        i32.const 1
        i32.ge_s
        br_if $B1
        i32.const -1
        local.set $l0
        br $B0
      end
      i32.const 0
      i32.load16_u offset=1003266
      i32.const -1
      i32.add
      local.set $l1
      i32.const 0
      local.set $l2
      i32.const 0
      local.set $l3
      block $B2
        block $B3
          local.get $l0
          i32.const 1
          i32.eq
          br_if $B3
          local.get $l0
          i32.const 1
          i32.and
          local.set $l4
          local.get $l0
          i32.const 2147483646
          i32.and
          local.set $l5
          i32.const 998592
          local.set $l0
          i32.const 0
          local.set $l2
          i32.const 0
          local.set $l3
          loop $L4
            block $B5
              block $B6
                local.get $l0
                i32.const -20
                i32.add
                i32.load
                i32.load offset=4
                local.tee $l6
                i32.const -1
                i32.eq
                br_if $B6
                local.get $l6
                local.get $l1
                i32.ne
                br_if $B5
              end
              local.get $l3
              i32.const 3233936
              i32.add
              local.get $l2
              i32.store8
              i32.const 0
              local.get $l3
              i32.const 1
              i32.add
              local.tee $l3
              i32.store offset=3233928
            end
            block $B7
              block $B8
                local.get $l0
                i32.load
                i32.load offset=4
                local.tee $l6
                i32.const -1
                i32.eq
                br_if $B8
                local.get $l6
                local.get $l1
                i32.ne
                br_if $B7
              end
              local.get $l3
              i32.const 3233936
              i32.add
              local.get $l2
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
            local.get $l0
            i32.const 40
            i32.add
            local.set $l0
            local.get $l5
            local.get $l2
            i32.const 2
            i32.add
            local.tee $l2
            i32.ne
            br_if $L4
          end
          local.get $l4
          i32.eqz
          br_if $B2
        end
        block $B9
          local.get $l2
          i32.const 20
          i32.mul
          i32.load offset=998572
          i32.load offset=4
          local.tee $l0
          i32.const -1
          i32.eq
          br_if $B9
          local.get $l0
          local.get $l1
          i32.ne
          br_if $B2
        end
        local.get $l3
        i32.const 3233936
        i32.add
        local.get $l2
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
      local.set $l0
    end
    i32.const 0
    i32.const 0
    i32.load offset=1003492
    local.tee $l3
    local.get $l0
    local.get $l3
    local.get $l0
    i32.lt_s
    select
    local.tee $l0
    i32.const 0
    local.get $l0
    i32.const 0
    i32.gt_s
    select
    i32.store offset=1003492)

  (func $f49 (type $t5) (param $p0 i32) (param $p1 i32) (result i32)
    (local $l2 i32)
    (local $l3 i32)
    i32.const 0
    local.set $l2
    block $B0
      local.get $p1
      i32.const 16
      i32.shr_u
      i32.const -1
      i32.add
      local.tee $l3
      i32.const 17
      i32.gt_u
      br_if $B0
      block $B1
        local.get $l3
        i32.const -5
        i32.add
        br_table $B0 $B1 $B1 $B1 $B1 $B1 $B1 $B1 $B1 $B1 $B0 $B1
      end
      block $B2
        local.get $p1
        i32.const 65280
        i32.and
        br_if $B2
        local.get $p1
        i32.const 1114111
        i32.gt_u
        br_if $B0
      end
      i32.const 1
      local.set $l2
      local.get $p0
      i32.load
      i32.load offset=4
      local.tee $p1
      i32.const -1
      i32.eq
      br_if $B0
      local.get $p1
      local.get $l3
      i32.eq
      br_if $B0
      local.get $l3
      i32.const 11
      i32.eq
      local.get $p0
      i32.load offset=4
      i32.load
      i32.const 94
      i32.eq
      i32.and
      local.set $l2
    end
    local.get $l2)

  (func $f50 (type $t17) (param $p0 i32) (param $p1 i32)
    (local $l2 i32)
    (local $l3 i32)
    (local $l4 i32)
    (local $l5 i32)
    (local $l6 i32)
    (local $l7 i32)
    (local $l8 i32)
    (local $l9 i32)
    (local $l10 i32)
    local.get $p0
    i32.const 0
    i32.const 160
    memory.fill
    block $B0
      block $B1
        local.get $p1
        i32.eqz
        br_if $B1
        i32.const 0
        i32.load8_u offset=998564
        i32.const 1
        i32.and
        i32.eqz
        br_if $B1
        i32.const 0
        local.set $l2
        i32.const 0
        i32.load offset=998568
        local.tee $l3
        i32.const 1
        i32.lt_s
        br_if $B1
        local.get $p0
        i32.const 52
        i32.add
        local.set $l4
        local.get $p0
        i32.const 4
        i32.add
        local.set $l5
        i32.const 998580
        local.set $l6
        i32.const 0
        local.set $l7
        loop $L2
          block $B3
            local.get $l6
            i32.load
            local.get $p1
            i32.ne
            br_if $B3
            local.get $l6
            i32.const 4
            i32.add
            i32.load
            local.set $l8
            local.get $l6
            i32.const -4
            i32.add
            i32.load
            local.set $l9
            local.get $p0
            local.get $p0
            i32.load
            i32.const 1
            i32.add
            i32.store
            local.get $p0
            local.get $p0
            i32.load offset=8
            local.get $l6
            i32.const 8
            i32.add
            i32.load
            i32.add
            i32.store offset=8
            block $B4
              local.get $l9
              i32.load
              local.tee $l10
              i32.const 63
              i32.ne
              br_if $B4
              i32.const 1
              local.set $l2
              br $B3
            end
            block $B5
              local.get $l9
              i32.load offset=16
              local.tee $l9
              i32.eqz
              br_if $B5
              i32.const 1
              local.set $l7
              local.get $l4
              local.get $l9
              i32.const 2
              i32.shl
              i32.add
              local.tee $l9
              local.get $l9
              i32.load
              i32.const 1
              i32.add
              i32.store
              br $B3
            end
            local.get $l10
            i32.const 12
            i32.ge_s
            br_if $B0
            local.get $l5
            local.get $l10
            i32.const 2
            i32.shl
            i32.add
            local.tee $l9
            local.get $l9
            i32.load
            local.get $l8
            i32.add
            i32.store
          end
          local.get $l6
          i32.const 20
          i32.add
          local.set $l6
          local.get $l3
          i32.const -1
          i32.add
          local.tee $l3
          br_if $L2
        end
        local.get $p0
        local.get $l2
        i32.store8 offset=156
        local.get $p0
        local.get $l7
        i32.store8 offset=157
        local.get $p0
        i32.load offset=120
        i32.eqz
        br_if $B1
        local.get $p0
        local.get $p0
        i32.load offset=8
        i32.const -3
        i32.add
        i32.store offset=8
      end
      return
    end
    local.get $p0
    local.get $l2
    i32.store8 offset=156
    local.get $p0
    local.get $l7
    i32.store8 offset=157
    i32.const 2
    i32.const 271901
    i32.const 40
    call $rm.rm_log
    unreachable)

  (func $f51 (type $t9) (param $p0 i32) (param $p1 i32) (param $p2 i32) (param $p3 i32) (result i32)
    (local $l4 i32)
    global.get $stack_pointer
    i32.const 16
    i32.sub
    local.tee $l4
    global.set $stack_pointer
    local.get $l4
    local.get $p3
    i32.store offset=12
    local.get $p0
    local.get $p1
    local.get $p2
    local.get $p3
    call $f68
    local.set $p3
    local.get $l4
    i32.const 16
    i32.add
    global.set $stack_pointer
    local.get $p3)

  (func $f52 (type $t17) (param $p0 i32) (param $p1 i32)
    (local $l2 i32)
    global.get $stack_pointer
    i32.const 432
    i32.sub
    local.tee $l2
    global.set $stack_pointer
    local.get $l2
    local.get $p1
    i32.store offset=12
    i32.const 0
    local.get $l2
    i32.const 16
    i32.add
    local.get $l2
    i32.const 16
    i32.add
    i32.const 401
    local.get $p0
    local.get $p1
    call $f68
    call $rm.rm_log
    local.get $l2
    i32.const 432
    i32.add
    global.set $stack_pointer)

  (func $f53 (type $t2) (param $p0 i32) (param $p1 i32) (param $p2 i32)
    (local $l3 i32)
    (local $l4 i32)
    (local $l5 i32)
    (local $l6 i32)
    global.get $stack_pointer
    i32.const 80
    i32.sub
    local.tee $l3
    global.set $stack_pointer
    block $B0
      local.get $p1
      i32.load offset=4
      local.tee $l4
      i32.load offset=20
      local.tee $l5
      br_if $B0
      local.get $p1
      i32.load
      i32.load offset=40
      local.set $l5
    end
    block $B1
      block $B2
        local.get $p2
        i32.eqz
        br_if $B2
        local.get $p1
        i32.load
        i32.load offset=44
        local.tee $l6
        i32.eqz
        br_if $B2
        local.get $l4
        i32.load
        i32.const 6
        i32.eq
        br_if $B2
        local.get $l3
        local.get $l6
        i32.store offset=64
        local.get $p0
        i32.const 120
        i32.const 274181
        local.get $l3
        i32.const 64
        i32.add
        call $f51
        drop
        br $B1
      end
      local.get $l4
      i32.load
      local.set $l4
      block $B3
        block $B4
          block $B5
            local.get $l5
            i32.eqz
            br_if $B5
            local.get $l4
            i32.const 6
            i32.eq
            br_if $B4
            local.get $l3
            local.get $l5
            i32.store offset=48
            local.get $p0
            i32.const 120
            i32.const 274181
            local.get $l3
            i32.const 48
            i32.add
            call $f51
            local.set $l5
            br $B3
          end
          local.get $l4
          i32.const 2
          i32.shl
          i32.const 309936
          i32.add
          i32.load
          local.set $l5
        end
        local.get $l3
        local.get $p1
        i32.load offset=12
        i32.store offset=36
        local.get $l3
        local.get $l5
        i32.store offset=32
        local.get $p0
        i32.const 120
        i32.const 273288
        local.get $l3
        i32.const 32
        i32.add
        call $f51
        local.set $l5
      end
      local.get $p1
      i32.load offset=16
      local.tee $l4
      i32.eqz
      br_if $B1
      i32.const 120
      local.get $l5
      i32.sub
      local.set $l6
      local.get $p0
      local.get $l5
      i32.add
      local.set $l5
      block $B6
        local.get $p2
        i32.eqz
        br_if $B6
        local.get $p1
        i32.load
        i32.load offset=4
        local.set $p1
        local.get $l3
        local.get $l4
        i32.store offset=4
        local.get $l3
        local.get $p1
        i32.const 2
        i32.shl
        i32.const 299184
        i32.add
        i32.load
        i32.store
        local.get $l5
        local.get $l6
        i32.const 273274
        local.get $l3
        call $f51
        drop
        br $B1
      end
      local.get $l3
      local.get $l4
      i32.store offset=16
      local.get $l5
      local.get $l6
      i32.const 272334
      local.get $l3
      i32.const 16
      i32.add
      call $f51
      drop
    end
    local.get $l3
    i32.const 80
    i32.add
    global.set $stack_pointer)

  (func $f54 (type $t15) (param $p0 i32)
    (local $l1 i32)
    (local $l2 i32)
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
              local.get $p0
              i32.load offset=4
              i32.eqz
              br_if $B4
              local.get $p0
              i32.load
              local.set $l2
              local.get $l1
              i32.const 0
              i32.store8 offset=16
              local.get $l2
              i32.const 5
              i32.add
              local.get $l1
              i32.const 16
              i32.add
              i32.const 1
              call $rm.rm_guest_write_bytes
              br_if $B3
              block $B5
                local.get $p0
                i32.const 1003176
                i32.ne
                br_if $B5
                i32.const 0
                i32.load offset=1003176
                local.set $l2
                local.get $l1
                i32.const 0
                i32.store8 offset=16
                local.get $l2
                i32.const 261
                i32.add
                local.get $l1
                i32.const 16
                i32.add
                i32.const 1
                call $rm.rm_guest_write_bytes
                br_if $B2
                i32.const 0
                i32.load offset=1003176
                local.set $l2
                local.get $l1
                i32.const 0
                i32.store offset=16
                local.get $l2
                i32.const 388
                i32.add
                local.get $l1
                i32.const 16
                i32.add
                i32.const 4
                call $rm.rm_guest_write_bytes
                br_if $B1
              end
              local.get $l1
              local.get $p0
              i32.load
              i32.store offset=8
              i32.const 0
              i32.load offset=342204
              i32.const 1476808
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
              br_if $B0
              local.get $p0
              i32.const 0
              i32.store offset=4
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
    i32.const 272055
    i32.const 43
    call $rm.rm_log
    unreachable)

  (func $f55 (type $t5) (param $p0 i32) (param $p1 i32) (result i32)
    (local $l2 i32)
    (local $l3 i32)
    (local $l4 i32)
    global.get $stack_pointer
    i32.const 16
    i32.sub
    local.tee $l2
    global.set $stack_pointer
    i32.const 0
    local.set $l3
    block $B0
      block $B1
        block $B2
          block $B3
            block $B4
              i32.const 0
              i32.load offset=342204
              i32.const 25734544
              i32.add
              local.get $l2
              i32.const 4
              call $rm.rm_guest_read_bytes
              br_if $B4
              block $B5
                local.get $p0
                i32.eqz
                br_if $B5
                local.get $l2
                i32.load
                local.tee $l4
                i32.eqz
                br_if $B5
                local.get $l4
                i32.const 80
                i32.add
                local.get $l2
                i32.const 7
                i32.add
                i32.const 1
                call $rm.rm_guest_read_bytes
                br_if $B3
                local.get $l2
                i32.load8_u offset=7
                i32.const 2
                i32.ne
                br_if $B5
                local.get $p0
                local.get $l2
                i32.const 8
                i32.add
                i32.const 4
                call $rm.rm_guest_read_bytes
                br_if $B2
                i32.const 0
                local.set $l3
                local.get $l2
                i32.load offset=8
                i32.const 0
                i32.load offset=342204
                local.get $p1
                i32.add
                i32.ne
                br_if $B5
                local.get $p0
                i32.const 5078
                i32.add
                local.get $l2
                i32.const 12
                i32.add
                i32.const 2
                call $rm.rm_guest_read_bytes
                br_if $B1
                local.get $l2
                i32.load16_s offset=12
                i32.const 1
                i32.lt_s
                br_if $B5
                local.get $p0
                i32.const 5068
                i32.add
                local.get $l2
                i32.const 15
                i32.add
                i32.const 1
                call $rm.rm_guest_read_bytes
                br_if $B0
                local.get $l2
                i32.load8_u offset=15
                i32.const 4
                i32.and
                i32.eqz
                local.set $l3
              end
              local.get $l2
              i32.const 16
              i32.add
              global.set $stack_pointer
              local.get $l3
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
    unreachable)

  (func $f56 (type $t3) (param $p0 i32) (result i32)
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
          local.get $p0
          i32.const 13096
          i32.add
          local.get $l1
          i32.const 4
          i32.add
          i32.const 4
          call $rm.rm_guest_read_bytes
          br_if $B2
          i32.const 0
          local.set $l2
          block $B3
            local.get $l1
            f32.load offset=4
            f32.const 0x0p+0 (;=0;)
            f32.gt
            i32.eqz
            br_if $B3
            local.get $p0
            i32.const 13100
            i32.add
            local.get $l1
            i32.const 8
            i32.add
            i32.const 4
            call $rm.rm_guest_read_bytes
            br_if $B1
            local.get $l1
            f32.load offset=8
            f32.const 0x0p+0 (;=0;)
            f32.gt
            i32.eqz
            br_if $B3
            local.get $p0
            i32.const 13104
            i32.add
            local.get $l1
            i32.const 12
            i32.add
            i32.const 4
            call $rm.rm_guest_read_bytes
            br_if $B0
            local.get $l1
            f32.load offset=12
            f32.const 0x0p+0 (;=0;)
            f32.gt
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
    unreachable)

  (func $f57 (type $t0) (param $p0 i32) (param $p1 i32) (param $p2 i32) (result i32)
    (local $l3 i32)
    global.get $stack_pointer
    i32.const 32
    i32.sub
    local.tee $l3
    global.set $stack_pointer
    block $B0
      i32.const 0
      i32.load offset=342204
      local.get $p0
      i32.add
      local.get $p1
      local.get $p2
      i32.const 0
      i32.const 0
      i32.const 0
      i32.const 0
      local.get $l3
      i32.const 12
      i32.add
      local.get $l3
      i32.const 28
      i32.add
      local.get $l3
      i32.const 16
      i32.add
      call $rm.rm_guest_call_fp
      i32.const 1
      i32.eq
      br_if $B0
      i32.const 2
      i32.const 272055
      i32.const 43
      call $rm.rm_log
      unreachable
    end
    local.get $l3
    i32.load offset=12
    local.set $p0
    local.get $l3
    i32.const 32
    i32.add
    global.set $stack_pointer
    local.get $p0)

  (func $f58 (type $t3) (param $p0 i32) (result i32)
    (local $l1 i32)
    (local $l2 i32)
    (local $l3 i32)
    (local $l4 i32)
    (local $l5 i32)
    (local $l6 i32)
    global.get $stack_pointer
    i32.const 64
    i32.sub
    local.tee $l1
    global.set $stack_pointer
    i32.const 16201
    local.set $l2
    i32.const 0
    local.set $l3
    i32.const 0
    local.set $l4
    block $B0
      block $B1
        block $B2
          block $B3
            block $B4
              loop $L5
                local.get $l1
                local.get $l2
                i32.store offset=40
                local.get $l1
                local.get $p0
                i32.store offset=36
                i32.const 0
                i32.load offset=342204
                i32.const 1688092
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
                br_if $B4
                block $B6
                  block $B7
                    local.get $l1
                    i32.load offset=44
                    local.tee $l5
                    br_if $B7
                    local.get $l4
                    local.set $l6
                    br $B6
                  end
                  local.get $l2
                  local.set $l6
                  local.get $l5
                  local.set $l3
                  local.get $l4
                  br_if $B3
                end
                local.get $l6
                local.set $l4
                local.get $l2
                i32.const 1
                i32.add
                local.tee $l2
                i32.const 16235
                i32.ne
                br_if $L5
              end
              i32.const 0
              local.set $l2
              local.get $l6
              i32.eqz
              br_if $B0
              local.get $l3
              i32.const 5
              i32.gt_u
              br_if $B0
              local.get $l6
              call $f69
              i32.eqz
              br_if $B0
              local.get $l1
              i64.const 4294967295
              i64.store offset=28 align=4
              local.get $l1
              local.get $l6
              i32.store offset=24
              local.get $l1
              local.get $p0
              i32.store offset=20
              i32.const 0
              i32.load offset=342204
              i32.const 1685500
              i32.add
              local.get $l1
              i32.const 20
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
              local.get $l6
              i32.store offset=16
              local.get $l1
              local.get $p0
              i32.store offset=12
              i32.const 0
              i32.load offset=342204
              i32.const 1688092
              i32.add
              local.get $l1
              i32.const 12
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
              br_if $B1
              block $B8
                local.get $l1
                i32.load offset=44
                local.tee $l2
                local.get $l3
                i32.const -1
                i32.add
                i32.eq
                br_if $B8
                i32.const 0
                local.set $l2
                i32.const 0
                i32.const 270341
                i32.const 21
                call $rm.rm_log
                br $B0
              end
              local.get $l1
              local.get $l2
              i32.store offset=8
              local.get $l1
              local.get $l3
              i32.store offset=4
              local.get $l1
              local.get $l6
              i32.store
              i32.const 273520
              local.get $l1
              call $f52
              local.get $l6
              local.set $l2
              br $B0
            end
            i32.const 2
            i32.const 272055
            i32.const 43
            call $rm.rm_log
            unreachable
          end
          i32.const 0
          local.set $l2
          i32.const 0
          i32.const 267690
          i32.const 30
          call $rm.rm_log
          br $B0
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
    local.get $l1
    i32.const 64
    i32.add
    global.set $stack_pointer
    local.get $l2)

  (func $f59 (type $t3) (param $p0 i32) (result i32)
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
            br_if $B3
            i32.const -1
            local.set $p0
            br $B2
          end
          block $B4
            i32.const 0
            i32.load offset=3110324
            local.tee $l2
            i32.eqz
            br_if $B4
            block $B5
              local.get $p0
              local.get $l2
              i32.eq
              br_if $B5
              i32.const 0
              i32.load offset=342204
              i32.const 25713496
              i32.add
              local.get $l1
              i32.const 8
              i32.add
              i32.const 4
              call $rm.rm_guest_read_bytes
              br_if $B1
              local.get $p0
              local.get $l1
              i32.load offset=8
              i32.const 124
              i32.add
              i32.ne
              br_if $B4
            end
            local.get $p0
            call $f43
            i32.const 0
            i32.load offset=3110328
            i32.ne
            br_if $B4
            i32.const 0
            i32.load offset=3110332
            local.set $p0
            br $B2
          end
          local.get $p0
          i32.const 1236
          i32.add
          local.get $l1
          i32.const 15
          i32.add
          i32.const 1
          call $rm.rm_guest_read_bytes
          br_if $B0
          local.get $l1
          i32.load8_u offset=15
          local.set $p0
        end
        local.get $l1
        i32.const 16
        i32.add
        global.set $stack_pointer
        local.get $p0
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

  (func $f60 (type $t3) (param $p0 i32) (result i32)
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
        local.get $p0
        i32.const 9482
        i32.add
        local.get $l1
        i32.const 12
        i32.add
        i32.const 2
        call $rm.rm_guest_read_bytes
        br_if $B1
        local.get $l1
        i32.load16_u offset=12
        local.set $l2
        local.get $p0
        i32.const 9478
        i32.add
        local.get $l1
        i32.const 14
        i32.add
        i32.const 2
        call $rm.rm_guest_read_bytes
        br_if $B0
        i32.const 0
        local.set $p0
        block $B2
          local.get $l1
          i32.load16_u offset=14
          i32.const 1
          i32.ne
          br_if $B2
          block $B3
            local.get $l2
            i32.const -77
            i32.add
            local.tee $l3
            i32.const 65535
            i32.and
            i32.const 7
            i32.gt_u
            br_if $B3
            i32.const 1
            local.set $p0
            i32.const 243
            local.get $l3
            i32.const 255
            i32.and
            i32.shr_u
            i32.const 1
            i32.and
            br_if $B2
          end
          local.get $l2
          i32.const -209
          i32.add
          i32.const 65535
          i32.and
          i32.const 6
          i32.lt_u
          local.set $p0
        end
        local.get $l1
        i32.const 16
        i32.add
        global.set $stack_pointer
        local.get $p0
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

  (func $f61 (type $t18) (param $p0 i32) (result f32)
    (local $l1 i32)
    (local $l2 f32)
    global.get $stack_pointer
    i32.const 16
    i32.sub
    local.tee $l1
    global.set $stack_pointer
    block $B0
      local.get $p0
      local.get $l1
      i32.const 12
      i32.add
      i32.const 4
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
    f32.load offset=12
    local.set $l2
    local.get $l1
    i32.const 16
    i32.add
    global.set $stack_pointer
    local.get $l2)

  (func $f62 (type $t19) (param $p0 i32) (param $p1 f32)
    (local $l2 i32)
    global.get $stack_pointer
    i32.const 16
    i32.sub
    local.tee $l2
    global.set $stack_pointer
    local.get $l2
    local.get $p1
    f32.store offset=12
    block $B0
      local.get $p0
      local.get $l2
      i32.const 12
      i32.add
      i32.const 4
      call $rm.rm_guest_write_bytes
      i32.eqz
      br_if $B0
      i32.const 2
      i32.const 272147
      i32.const 49
      call $rm.rm_log
      unreachable
    end
    local.get $l2
    i32.const 16
    i32.add
    global.set $stack_pointer)

  (func $f63 (type $t17) (param $p0 i32) (param $p1 i32)
    (local $l2 i32)
    (local $l3 i32)
    (local $l4 i32)
    (local $l5 i32)
    (local $l6 f32)
    (local $l7 i64)
    global.get $stack_pointer
    i32.const 48
    i32.sub
    local.tee $l2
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
                            i32.const 0
                            i32.load offset=341968
                            local.tee $l3
                            i32.const 16209
                            i32.eq
                            br_if $B11
                            i32.const 50
                            i32.const 0
                            local.get $l3
                            i32.const 16234
                            i32.eq
                            select
                            local.set $l3
                            br $B10
                          end
                          i32.const 0
                          i32.load offset=342204
                          i32.const 25713496
                          i32.add
                          local.get $l2
                          i32.const 32
                          i32.add
                          i32.const 4
                          call $rm.rm_guest_read_bytes
                          br_if $B9
                          local.get $l2
                          i32.load offset=32
                          local.tee $l4
                          i32.const 28
                          i32.add
                          local.get $l2
                          i32.const 32
                          i32.add
                          i32.const 4
                          call $rm.rm_guest_read_bytes
                          br_if $B8
                          block $B12
                            local.get $l2
                            i32.load offset=32
                            local.tee $l3
                            i32.eqz
                            br_if $B12
                            local.get $l3
                            i32.const 0
                            i32.load offset=341952
                            i32.eq
                            br_if $B12
                            local.get $l3
                            i32.const 4180
                            i32.add
                            local.get $l2
                            i32.const 32
                            i32.add
                            i32.const 1
                            call $rm.rm_guest_read_bytes
                            br_if $B7
                            i32.const 0
                            local.set $l3
                            local.get $l2
                            i32.load8_u offset=32
                            local.set $l5
                            i32.const 0
                            i32.load offset=341952
                            i32.const 4180
                            i32.add
                            local.get $l2
                            i32.const 32
                            i32.add
                            i32.const 1
                            call $rm.rm_guest_read_bytes
                            br_if $B6
                            local.get $l5
                            i32.const 255
                            i32.and
                            local.get $l2
                            i32.load8_u offset=32
                            i32.eq
                            br_if $B10
                          end
                          local.get $l4
                          i32.const 32
                          i32.add
                          local.get $l2
                          i32.const 32
                          i32.add
                          i32.const 4
                          call $rm.rm_guest_read_bytes
                          br_if $B8
                          block $B13
                            local.get $l2
                            i32.load offset=32
                            local.tee $l3
                            i32.eqz
                            br_if $B13
                            local.get $l3
                            i32.const 0
                            i32.load offset=341952
                            i32.eq
                            br_if $B13
                            local.get $l3
                            i32.const 4180
                            i32.add
                            local.get $l2
                            i32.const 32
                            i32.add
                            i32.const 1
                            call $rm.rm_guest_read_bytes
                            br_if $B7
                            i32.const 0
                            local.set $l3
                            local.get $l2
                            i32.load8_u offset=32
                            local.set $l5
                            i32.const 0
                            i32.load offset=341952
                            i32.const 4180
                            i32.add
                            local.get $l2
                            i32.const 32
                            i32.add
                            i32.const 1
                            call $rm.rm_guest_read_bytes
                            br_if $B6
                            local.get $l5
                            i32.const 255
                            i32.and
                            local.get $l2
                            i32.load8_u offset=32
                            i32.eq
                            br_if $B10
                          end
                          local.get $l4
                          i32.const 36
                          i32.add
                          local.get $l2
                          i32.const 32
                          i32.add
                          i32.const 4
                          call $rm.rm_guest_read_bytes
                          br_if $B8
                          block $B14
                            local.get $l2
                            i32.load offset=32
                            local.tee $l3
                            i32.eqz
                            br_if $B14
                            local.get $l3
                            i32.const 0
                            i32.load offset=341952
                            i32.eq
                            br_if $B14
                            local.get $l3
                            i32.const 4180
                            i32.add
                            local.get $l2
                            i32.const 32
                            i32.add
                            i32.const 1
                            call $rm.rm_guest_read_bytes
                            br_if $B7
                            i32.const 0
                            local.set $l3
                            local.get $l2
                            i32.load8_u offset=32
                            local.set $l5
                            i32.const 0
                            i32.load offset=341952
                            i32.const 4180
                            i32.add
                            local.get $l2
                            i32.const 32
                            i32.add
                            i32.const 1
                            call $rm.rm_guest_read_bytes
                            br_if $B6
                            local.get $l5
                            i32.const 255
                            i32.and
                            local.get $l2
                            i32.load8_u offset=32
                            i32.eq
                            br_if $B10
                          end
                          local.get $l4
                          i32.const 40
                          i32.add
                          local.get $l2
                          i32.const 32
                          i32.add
                          i32.const 4
                          call $rm.rm_guest_read_bytes
                          br_if $B8
                          block $B15
                            local.get $l2
                            i32.load offset=32
                            local.tee $l3
                            i32.eqz
                            br_if $B15
                            local.get $l3
                            i32.const 0
                            i32.load offset=341952
                            i32.eq
                            br_if $B15
                            local.get $l3
                            i32.const 4180
                            i32.add
                            local.get $l2
                            i32.const 32
                            i32.add
                            i32.const 1
                            call $rm.rm_guest_read_bytes
                            br_if $B7
                            i32.const 0
                            local.set $l3
                            local.get $l2
                            i32.load8_u offset=32
                            local.set $l4
                            i32.const 0
                            i32.load offset=341952
                            i32.const 4180
                            i32.add
                            local.get $l2
                            i32.const 32
                            i32.add
                            i32.const 1
                            call $rm.rm_guest_read_bytes
                            br_if $B6
                            local.get $l4
                            i32.const 255
                            i32.and
                            local.get $l2
                            i32.load8_u offset=32
                            i32.eq
                            br_if $B10
                          end
                          i32.const 100
                          local.set $l3
                        end
                        local.get $l3
                        i32.const 15
                        i32.add
                        local.get $l3
                        i32.const 0
                        i32.load offset=341972
                        local.tee $l5
                        i32.const 16129
                        i32.eq
                        select
                        local.set $l4
                        block $B16
                          local.get $l5
                          i32.const 16131
                          i32.ne
                          br_if $B16
                          i32.const 0
                          i32.load offset=342204
                          i32.const 34760548
                          i32.add
                          local.get $l2
                          i32.const 32
                          i32.add
                          i32.const 4
                          call $rm.rm_guest_read_bytes
                          br_if $B5
                          local.get $l2
                          i32.load offset=32
                          local.tee $l5
                          i32.eqz
                          br_if $B16
                          local.get $l5
                          i32.const 56
                          i32.add
                          local.get $l2
                          i32.const 32
                          i32.add
                          i32.const 4
                          call $rm.rm_guest_read_bytes
                          br_if $B4
                          local.get $l2
                          f32.load offset=32
                          local.tee $l6
                          f32.const 0x1p+0 (;=1;)
                          f32.ge
                          i32.eqz
                          br_if $B16
                          local.get $l6
                          f32.const 0x1.e2p+7 (;=241;)
                          f32.lt
                          i32.eqz
                          br_if $B16
                          local.get $l2
                          local.get $p0
                          i32.store offset=24
                          i32.const 0
                          i32.load offset=342204
                          i32.const 3822436
                          i32.add
                          local.get $l2
                          i32.const 24
                          i32.add
                          i32.const 1
                          i32.const 0
                          i32.const 0
                          i32.const 0
                          i32.const 0
                          local.get $l2
                          i32.const 28
                          i32.add
                          local.get $l2
                          i32.const 44
                          i32.add
                          local.get $l2
                          i32.const 32
                          i32.add
                          call $rm.rm_guest_call_fp
                          i32.const 1
                          i32.ne
                          br_if $B3
                          local.get $l2
                          i64.load32_u offset=28
                          local.set $l7
                          local.get $p0
                          i32.const 28
                          i32.add
                          local.get $l2
                          i32.const 32
                          i32.add
                          i32.const 4
                          call $rm.rm_guest_read_bytes
                          br_if $B2
                          block $B17
                            block $B18
                              local.get $l7
                              local.get $l2
                              i64.load32_u offset=32
                              i64.sub
                              local.get $l6
                              i32.trunc_sat_f32_s
                              i32.const 60
                              i32.mul
                              i64.extend_i32_s
                              i64.div_s
                              local.tee $l7
                              i64.const 15
                              i64.ge_s
                              br_if $B18
                              i32.const 0
                              local.set $l4
                              br $B17
                            end
                            block $B19
                              local.get $l7
                              i64.const 20
                              i64.ge_u
                              br_if $B19
                              i32.const 25
                              local.set $l4
                              br $B17
                            end
                            block $B20
                              local.get $l7
                              i64.const 25
                              i64.ge_u
                              br_if $B20
                              i32.const 50
                              local.set $l4
                              br $B17
                            end
                            block $B21
                              local.get $l7
                              i64.const 30
                              i64.ge_u
                              br_if $B21
                              i32.const 100
                              local.set $l4
                              br $B17
                            end
                            i32.const 150
                            i32.const 200
                            local.get $l7
                            i64.const 35
                            i64.lt_u
                            select
                            local.set $l4
                          end
                          local.get $l4
                          local.get $l3
                          i32.add
                          local.set $l4
                        end
                        block $B22
                          block $B23
                            local.get $p1
                            br_if $B23
                            local.get $l4
                            i32.const 0
                            i32.load offset=341980
                            i32.eq
                            br_if $B22
                          end
                          i32.const 0
                          local.get $l4
                          i32.store offset=341980
                          local.get $l2
                          i32.const 0
                          i32.load offset=341956
                          i32.store offset=20
                          i32.const 0
                          i32.load offset=342204
                          i32.const 2554916
                          i32.add
                          local.get $l2
                          i32.const 20
                          i32.add
                          i32.const 1
                          i32.const 0
                          i32.const 0
                          i32.const 0
                          i32.const 0
                          local.get $l2
                          i32.const 28
                          i32.add
                          local.get $l2
                          i32.const 44
                          i32.add
                          local.get $l2
                          i32.const 32
                          i32.add
                          call $rm.rm_guest_call_fp
                          i32.const 1
                          i32.ne
                          br_if $B1
                          i32.const 0
                          i32.load offset=341968
                          local.tee $l3
                          i32.eqz
                          br_if $B22
                          local.get $l3
                          i32.const 18
                          i32.mul
                          i32.const -15000
                          i32.add
                          i32.load16_u
                          local.tee $l3
                          i32.eqz
                          br_if $B22
                          local.get $l2
                          local.get $l3
                          i32.store offset=16
                          local.get $l2
                          i32.const 0
                          i32.load offset=341952
                          i32.store offset=12
                          i32.const 0
                          i32.load offset=342204
                          i32.const 2647236
                          i32.add
                          local.get $l2
                          i32.const 12
                          i32.add
                          i32.const 2
                          i32.const 0
                          i32.const 0
                          i32.const 0
                          i32.const 0
                          local.get $l2
                          i32.const 28
                          i32.add
                          local.get $l2
                          i32.const 44
                          i32.add
                          local.get $l2
                          i32.const 32
                          i32.add
                          call $rm.rm_guest_call_fp
                          i32.const 1
                          i32.ne
                          br_if $B0
                          local.get $l2
                          local.get $l3
                          i32.store
                          local.get $l2
                          local.get $l2
                          i32.load offset=28
                          i32.store offset=4
                          i32.const 272951
                          local.get $l2
                          call $f52
                        end
                        local.get $l2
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
    i32.const 272055
    i32.const 43
    call $rm.rm_log
    unreachable)

  (func $f64 (type $t3) (param $p0 i32) (result i32)
    (local $l1 i32)
    global.get $stack_pointer
    i32.const 16
    i32.sub
    local.tee $l1
    global.set $stack_pointer
    block $B0
      i32.const 0
      i32.load offset=342204
      local.get $p0
      i32.add
      local.get $l1
      i32.const 12
      i32.add
      i32.const 4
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
    i32.load offset=12
    local.set $p0
    local.get $l1
    i32.const 16
    i32.add
    global.set $stack_pointer
    local.get $p0)

  (func $f65 (type $t3) (param $p0 i32) (result i32)
    (local $l1 i32)
    global.get $stack_pointer
    i32.const 16
    i32.sub
    local.tee $l1
    global.set $stack_pointer
    block $B0
      local.get $p0
      local.get $l1
      i32.const 12
      i32.add
      i32.const 4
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
    i32.load offset=12
    local.set $p0
    local.get $l1
    i32.const 16
    i32.add
    global.set $stack_pointer
    local.get $p0)

  (func $f66 (type $t3) (param $p0 i32) (result i32)
    (local $l1 i32)
    global.get $stack_pointer
    i32.const 16
    i32.sub
    local.tee $l1
    global.set $stack_pointer
    block $B0
      local.get $p0
      local.get $l1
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
    local.get $l1
    i32.load8_u offset=15
    local.set $p0
    local.get $l1
    i32.const 16
    i32.add
    global.set $stack_pointer
    local.get $p0)

  (func $f67 (type $t3) (param $p0 i32) (result i32)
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
    i32.load16_u offset=14
    local.set $p0
    local.get $l1
    i32.const 16
    i32.add
    global.set $stack_pointer
    local.get $p0)

  (func $f68 (type $t9) (param $p0 i32) (param $p1 i32) (param $p2 i32) (param $p3 i32) (result i32)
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
    i32.const 16
    i32.sub
    local.tee $l4
    global.set $stack_pointer
    i32.const 0
    local.set $l5
    block $B0
      block $B1
        local.get $p2
        i32.load8_u
        local.tee $l6
        i32.eqz
        br_if $B1
        local.get $p1
        i32.const -1
        i32.add
        local.set $l7
        local.get $l4
        i32.const 2
        i32.add
        local.set $l8
        local.get $l4
        i32.const 1
        i32.add
        local.set $l9
        i32.const 0
        local.set $l5
        loop $L2
          local.get $l4
          i32.const 0
          i32.store offset=8
          local.get $l4
          i64.const 0
          i64.store
          block $B3
            block $B4
              block $B5
                block $B6
                  block $B7
                    block $B8
                      block $B9
                        block $B10
                          local.get $l6
                          i32.const 255
                          i32.and
                          i32.const -36
                          i32.add
                          br_table $B10 $B8 $B5 $B5 $B5 $B5 $B5 $B5 $B5 $B5 $B5 $B5 $B5 $B5 $B5 $B5 $B5 $B5 $B5 $B5 $B5 $B5 $B5 $B5 $B5 $B5 $B5 $B5 $B9 $B5
                        end
                        local.get $p3
                        i32.load
                        local.set $l10
                        br $B6
                      end
                      local.get $p3
                      i32.load
                      local.set $p1
                      i32.const 0
                      local.set $l6
                      i32.const 1
                      local.set $l11
                      loop $L11
                        local.get $l4
                        local.get $l6
                        local.tee $l12
                        i32.add
                        local.get $p1
                        local.get $p1
                        i32.const 10
                        i32.div_u
                        local.tee $l13
                        i32.const 10
                        i32.mul
                        i32.sub
                        i32.const 48
                        i32.or
                        i32.store8
                        local.get $l11
                        local.tee $l14
                        i32.const 1
                        i32.add
                        local.set $l11
                        local.get $l12
                        i32.const 1
                        i32.add
                        local.set $l6
                        local.get $p1
                        i32.const 9
                        i32.gt_u
                        local.set $l15
                        local.get $l13
                        local.set $p1
                        local.get $l15
                        br_if $L11
                      end
                      local.get $l4
                      local.set $l10
                      local.get $l12
                      i32.eqz
                      br_if $B6
                      i32.const 0
                      local.set $p1
                      block $B12
                        local.get $l14
                        i32.const 1
                        i32.shr_u
                        i32.const 1
                        i32.eq
                        br_if $B12
                        i32.const 0
                        local.set $l11
                        i32.const 0
                        local.get $l6
                        i32.const 1
                        i32.shr_u
                        i32.const 2147483646
                        i32.and
                        i32.sub
                        local.set $l16
                        local.get $l4
                        local.get $l6
                        i32.add
                        local.set $l6
                        local.get $l4
                        local.set $p1
                        loop $L13
                          local.get $p1
                          i32.load8_u
                          local.set $l13
                          local.get $p1
                          local.get $l6
                          local.get $l11
                          i32.add
                          i32.const -1
                          i32.add
                          local.tee $l15
                          i32.load8_u
                          i32.store8
                          local.get $l15
                          local.get $l13
                          i32.store8
                          local.get $p1
                          i32.const 1
                          i32.add
                          local.tee $l13
                          i32.load8_u
                          local.set $l15
                          local.get $l13
                          local.get $l11
                          i32.const -2
                          i32.add
                          local.tee $l11
                          local.get $l6
                          i32.add
                          local.tee $l17
                          i32.load8_u
                          i32.store8
                          local.get $l17
                          local.get $l15
                          i32.store8
                          local.get $p1
                          i32.const 2
                          i32.add
                          local.set $p1
                          local.get $l16
                          local.get $l11
                          i32.ne
                          br_if $L13
                        end
                        local.get $l14
                        i32.const 2
                        i32.and
                        i32.eqz
                        br_if $B7
                        i32.const 0
                        local.get $l11
                        i32.sub
                        local.set $p1
                      end
                      local.get $l4
                      local.get $p1
                      i32.add
                      local.tee $l6
                      i32.load8_u
                      local.set $l11
                      local.get $l6
                      local.get $l4
                      local.get $l12
                      local.get $p1
                      i32.sub
                      i32.add
                      local.tee $p1
                      i32.load8_u
                      i32.store8
                      local.get $p1
                      local.get $l11
                      i32.store8
                      br $B6
                    end
                    block $B14
                      local.get $p3
                      i32.load
                      local.tee $p1
                      i32.const 0
                      i32.lt_s
                      br_if $B14
                      i32.const 0
                      local.set $l6
                      i32.const 1
                      local.set $l11
                      loop $L15
                        local.get $l4
                        local.get $l6
                        local.tee $l12
                        i32.add
                        local.get $p1
                        local.get $p1
                        i32.const 10
                        i32.div_u
                        local.tee $l13
                        i32.const 10
                        i32.mul
                        i32.sub
                        i32.const 48
                        i32.or
                        i32.store8
                        local.get $l11
                        local.tee $l14
                        i32.const 1
                        i32.add
                        local.set $l11
                        local.get $l12
                        i32.const 1
                        i32.add
                        local.set $l6
                        local.get $p1
                        i32.const 9
                        i32.gt_u
                        local.set $l15
                        local.get $l13
                        local.set $p1
                        local.get $l15
                        br_if $L15
                      end
                      local.get $l4
                      local.set $l10
                      local.get $l12
                      i32.eqz
                      br_if $B6
                      i32.const 0
                      local.set $p1
                      block $B16
                        local.get $l14
                        i32.const 1
                        i32.shr_u
                        i32.const 1
                        i32.eq
                        br_if $B16
                        i32.const 0
                        local.set $l11
                        i32.const 0
                        local.get $l6
                        i32.const 1
                        i32.shr_u
                        i32.const 2147483646
                        i32.and
                        i32.sub
                        local.set $l16
                        local.get $l4
                        local.get $l6
                        i32.add
                        local.set $l6
                        local.get $l4
                        local.set $p1
                        loop $L17
                          local.get $p1
                          i32.load8_u
                          local.set $l13
                          local.get $p1
                          local.get $l6
                          local.get $l11
                          i32.add
                          i32.const -1
                          i32.add
                          local.tee $l15
                          i32.load8_u
                          i32.store8
                          local.get $l15
                          local.get $l13
                          i32.store8
                          local.get $p1
                          i32.const 1
                          i32.add
                          local.tee $l13
                          i32.load8_u
                          local.set $l15
                          local.get $l13
                          local.get $l11
                          i32.const -2
                          i32.add
                          local.tee $l11
                          local.get $l6
                          i32.add
                          local.tee $l17
                          i32.load8_u
                          i32.store8
                          local.get $l17
                          local.get $l15
                          i32.store8
                          local.get $p1
                          i32.const 2
                          i32.add
                          local.set $p1
                          local.get $l16
                          local.get $l11
                          i32.ne
                          br_if $L17
                        end
                        local.get $l14
                        i32.const 2
                        i32.and
                        i32.eqz
                        br_if $B7
                        i32.const 0
                        local.get $l11
                        i32.sub
                        local.set $p1
                      end
                      local.get $l4
                      local.get $p1
                      i32.add
                      local.tee $l6
                      i32.load8_u
                      local.set $l11
                      local.get $l6
                      local.get $l4
                      local.get $l12
                      local.get $p1
                      i32.sub
                      i32.add
                      local.tee $p1
                      i32.load8_u
                      i32.store8
                      local.get $p1
                      local.get $l11
                      i32.store8
                      br $B6
                    end
                    local.get $l4
                    i32.const 45
                    i32.store8
                    i32.const 0
                    local.set $l6
                    i32.const 0
                    local.get $p1
                    i32.sub
                    local.set $p1
                    i32.const 1
                    local.set $l11
                    loop $L18
                      local.get $l9
                      local.get $l6
                      local.tee $l12
                      i32.add
                      local.get $p1
                      local.get $p1
                      i32.const 10
                      i32.div_u
                      local.tee $l13
                      i32.const 10
                      i32.mul
                      i32.sub
                      i32.const 48
                      i32.or
                      i32.store8
                      local.get $l11
                      local.tee $l14
                      i32.const 1
                      i32.add
                      local.set $l11
                      local.get $l12
                      i32.const 1
                      i32.add
                      local.set $l6
                      local.get $p1
                      i32.const 9
                      i32.gt_u
                      local.set $l15
                      local.get $l13
                      local.set $p1
                      local.get $l15
                      br_if $L18
                    end
                    local.get $l4
                    local.set $l10
                    local.get $l12
                    i32.eqz
                    br_if $B6
                    i32.const 0
                    local.set $p1
                    block $B19
                      local.get $l14
                      i32.const 1
                      i32.shr_u
                      i32.const 1
                      i32.eq
                      br_if $B19
                      i32.const 0
                      local.set $l11
                      i32.const 0
                      local.get $l6
                      i32.const 1
                      i32.shr_u
                      i32.const 2147483646
                      i32.and
                      i32.sub
                      local.set $l17
                      local.get $l4
                      local.get $l6
                      i32.add
                      local.set $l16
                      local.get $l8
                      local.set $p1
                      loop $L20
                        local.get $p1
                        i32.const -1
                        i32.add
                        local.tee $l13
                        i32.load8_u
                        local.set $l15
                        local.get $l13
                        local.get $l16
                        local.get $l11
                        i32.add
                        local.tee $l6
                        i32.load8_u
                        i32.store8
                        local.get $l6
                        local.get $l15
                        i32.store8
                        local.get $p1
                        i32.load8_u
                        local.set $l13
                        local.get $p1
                        local.get $l6
                        i32.const -1
                        i32.add
                        local.tee $l6
                        i32.load8_u
                        i32.store8
                        local.get $l6
                        local.get $l13
                        i32.store8
                        local.get $p1
                        i32.const 2
                        i32.add
                        local.set $p1
                        local.get $l17
                        local.get $l11
                        i32.const -2
                        i32.add
                        local.tee $l11
                        i32.ne
                        br_if $L20
                      end
                      local.get $l14
                      i32.const 2
                      i32.and
                      i32.eqz
                      br_if $B6
                      i32.const 0
                      local.get $l11
                      i32.sub
                      local.set $p1
                    end
                    local.get $l9
                    local.get $p1
                    i32.add
                    local.tee $l6
                    i32.load8_u
                    local.set $l11
                    local.get $l6
                    local.get $l9
                    local.get $l12
                    local.get $p1
                    i32.sub
                    i32.add
                    local.tee $p1
                    i32.load8_u
                    i32.store8
                    local.get $p1
                    local.get $l11
                    i32.store8
                    br $B6
                  end
                  local.get $l4
                  local.set $l10
                end
                local.get $p3
                i32.const 4
                i32.add
                local.set $p3
                local.get $l10
                i32.load8_u
                local.tee $l6
                br_if $B4
                br $B3
              end
              local.get $l4
              local.get $l6
              i32.store8
              local.get $l4
              local.set $l10
            end
            local.get $l5
            local.get $l7
            i32.ge_s
            br_if $B0
            local.get $l5
            local.get $l7
            local.get $l5
            local.get $l7
            i32.gt_s
            select
            local.set $l12
            local.get $l10
            i32.const 1
            i32.add
            local.set $p1
            block $B21
              loop $L22
                local.get $p0
                local.get $l5
                i32.add
                local.get $l6
                i32.store8
                local.get $p1
                i32.load8_u
                local.tee $l6
                i32.eqz
                br_if $B21
                local.get $p1
                i32.const 1
                i32.add
                local.set $p1
                local.get $l12
                local.get $l5
                i32.const 1
                i32.add
                local.tee $l5
                i32.eq
                br_if $B0
                br $L22
              end
            end
            local.get $l5
            i32.const 1
            i32.add
            local.set $l5
          end
          local.get $p2
          i32.load8_u offset=1
          local.set $l6
          local.get $p2
          i32.const 1
          i32.add
          local.set $p2
          local.get $l6
          br_if $L2
        end
      end
      local.get $p0
      local.get $l5
      i32.add
      i32.const 0
      i32.store8
      local.get $l4
      i32.const 16
      i32.add
      global.set $stack_pointer
      local.get $l5
      return
    end
    i32.const 2
    i32.const 271822
    i32.const 22
    call $rm.rm_log
    unreachable)

  (func $f69 (type $t3) (param $p0 i32) (result i32)
    (local $l1 i32)
    (local $l2 i32)
    (local $l3 i32)
    (local $l4 i32)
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
                block $B6
                  i32.const 0
                  i32.load offset=342204
                  i32.const 25527208
                  i32.add
                  local.get $l1
                  i32.const 16
                  i32.add
                  i32.const 4
                  call $rm.rm_guest_read_bytes
                  br_if $B6
                  block $B7
                    local.get $l1
                    i32.load offset=16
                    local.tee $l3
                    i32.eqz
                    br_if $B7
                    local.get $l3
                    i32.const 28
                    i32.add
                    local.get $l1
                    i32.const 16
                    i32.add
                    i32.const 4
                    call $rm.rm_guest_read_bytes
                    br_if $B5
                    local.get $l1
                    i32.load offset=16
                    i32.eqz
                    br_if $B7
                    local.get $l1
                    local.get $p0
                    i32.store offset=8
                    local.get $l1
                    local.get $l3
                    i32.store offset=4
                    i32.const 0
                    local.set $l2
                    i32.const 0
                    i32.load offset=342204
                    i32.const 1655336
                    i32.add
                    local.get $l1
                    i32.const 4
                    i32.add
                    i32.const 2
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
                    local.get $l1
                    i32.load offset=12
                    local.tee $l3
                    i32.eqz
                    br_if $B7
                    local.get $l3
                    i32.const 8
                    i32.add
                    local.get $l1
                    i32.const 16
                    i32.add
                    i32.const 4
                    call $rm.rm_guest_read_bytes
                    br_if $B3
                    local.get $l1
                    i32.load offset=16
                    local.get $p0
                    i32.ne
                    br_if $B7
                    local.get $l3
                    i32.const 16
                    i32.add
                    local.get $l1
                    i32.const 16
                    i32.add
                    i32.const 2
                    call $rm.rm_guest_read_bytes
                    br_if $B2
                    local.get $p0
                    local.get $l1
                    i32.load16_u offset=16
                    i32.ne
                    br_if $B7
                    block $B8
                      local.get $p0
                      i32.const 16000
                      i32.ne
                      br_if $B8
                      local.get $l3
                      i32.const 24
                      i32.add
                      local.get $l1
                      i32.const 16
                      i32.add
                      i32.const 1
                      call $rm.rm_guest_read_bytes
                      br_if $B1
                      local.get $l1
                      i32.load8_u offset=16
                      i32.const 22
                      i32.ne
                      br_if $B7
                      local.get $l3
                      i32.const 28
                      i32.add
                      call $f65
                      i32.const 25
                      i32.eq
                      local.set $l2
                      br $B7
                    end
                    block $B9
                      block $B10
                        local.get $p0
                        i32.const -16101
                        i32.add
                        local.tee $l4
                        i32.const 31
                        i32.lt_u
                        br_if $B10
                        local.get $p0
                        i32.const -16201
                        i32.add
                        i32.const 33
                        i32.gt_u
                        br_if $B9
                      end
                      local.get $l3
                      i32.const 14
                      i32.add
                      local.get $l1
                      i32.const 16
                      i32.add
                      i32.const 1
                      call $rm.rm_guest_read_bytes
                      br_if $B0
                      local.get $l1
                      i32.load8_u offset=16
                      i32.const 5
                      i32.ne
                      br_if $B7
                      i32.const 0
                      local.set $l2
                      i32.const 257
                      i32.const 0
                      local.get $l4
                      i32.const 31
                      i32.lt_u
                      local.tee $p0
                      select
                      local.get $l3
                      i32.const 20
                      i32.add
                      call $f67
                      i32.ne
                      br_if $B7
                      i32.const 8
                      i32.const 36
                      local.get $p0
                      select
                      local.get $l3
                      i32.const 24
                      i32.add
                      call $f66
                      i32.eq
                      local.set $l2
                      br $B7
                    end
                    local.get $p0
                    i32.const 16235
                    i32.ne
                    br_if $B7
                    local.get $l3
                    i32.const 12
                    i32.add
                    call $f65
                    i32.const 16777215
                    i32.and
                    i32.const 6489600
                    i32.eq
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
    unreachable)
