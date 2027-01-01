;; 等级制-允许免素材 · 奖励、票券、商店与歌姬
  (func $award (type $t15) (param $p0 i32)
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
    global.get $stack_pointer
    i32.const 64
    i32.sub
    local.tee $l1
    global.set $stack_pointer
    block $B0
      local.get $p0
      i32.const 0
      call $rm.rm_call_arg
      local.tee $p0
      i32.eqz
      br_if $B0
      block $B1
        block $B2
          block $B3
            block $B4
              block $B5
                block $B6
                  block $B7
                    block $B8
                      local.get $p0
                      i32.const 56
                      i32.add
                      local.get $l1
                      i32.const 48
                      i32.add
                      i32.const 4
                      call $rm.rm_guest_read_bytes
                      br_if $B8
                      local.get $l1
                      i32.load offset=48
                      br_if $B0
                      local.get $p0
                      i32.const 96
                      i32.add
                      local.get $l1
                      i32.const 48
                      i32.add
                      i32.const 4
                      call $rm.rm_guest_read_bytes
                      br_if $B7
                      local.get $l1
                      i32.load offset=48
                      i32.const 48
                      i32.ne
                      br_if $B0
                      local.get $p0
                      i32.const 92
                      i32.add
                      local.get $l1
                      i32.const 48
                      i32.add
                      i32.const 4
                      call $rm.rm_guest_read_bytes
                      br_if $B6
                      local.get $l1
                      i32.load offset=48
                      local.set $l2
                      i32.const 0
                      i32.load offset=341356
                      i32.const 25734544
                      i32.add
                      local.get $l1
                      i32.const 48
                      i32.add
                      i32.const 4
                      call $rm.rm_guest_read_bytes
                      br_if $B5
                      local.get $l2
                      i32.eqz
                      br_if $B0
                      local.get $l1
                      i32.load offset=48
                      local.tee $l3
                      i32.eqz
                      br_if $B0
                      local.get $l1
                      i64.const 4294967298
                      i64.store offset=36 align=4
                      local.get $l1
                      local.get $l3
                      i32.store offset=32
                      i32.const 0
                      i32.load offset=341356
                      i32.const 3825360
                      i32.add
                      local.get $l1
                      i32.const 32
                      i32.add
                      i32.const 3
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
                      local.get $l1
                      i32.load offset=44
                      i32.const 1
                      i32.ne
                      br_if $B0
                      local.get $l3
                      i32.const 164
                      i32.add
                      local.get $l1
                      i32.const 48
                      i32.add
                      i32.const 4
                      call $rm.rm_guest_read_bytes
                      br_if $B3
                      local.get $l1
                      i32.load offset=48
                      local.tee $l3
                      i32.eqz
                      br_if $B0
                      local.get $l3
                      i32.const 8
                      i32.add
                      call $f65
                      local.set $l4
                      local.get $l3
                      i32.const 27
                      i32.add
                      call $f66
                      local.set $l5
                      local.get $l3
                      i32.const 14
                      i32.add
                      call $f66
                      local.set $l6
                      local.get $l3
                      i32.const 15
                      i32.add
                      call $f66
                      local.set $l7
                      local.get $l3
                      i32.const 12
                      i32.add
                      call $f66
                      local.set $l8
                      i32.const 25713496
                      call $f64
                      local.set $l9
                      i32.const 25741896
                      call $f64
                      local.set $l10
                      local.get $l4
                      i32.eqz
                      br_if $B0
                      local.get $l10
                      i32.eqz
                      br_if $B0
                      local.get $l6
                      i32.const -101
                      i32.add
                      i32.const 255
                      i32.and
                      i32.const 10
                      i32.lt_u
                      local.set $l11
                      local.get $l6
                      i32.const -1
                      i32.add
                      i32.const 255
                      i32.and
                      i32.const 10
                      i32.lt_u
                      local.set $l12
                      block $B9
                        block $B10
                          local.get $l6
                          i32.const 255
                          i32.and
                          local.tee $l13
                          i32.const 7
                          i32.eq
                          br_if $B10
                          i32.const 0
                          local.set $l14
                          local.get $l7
                          i32.const 5
                          i32.eq
                          local.get $l13
                          i32.const 11
                          i32.lt_u
                          i32.and
                          i32.eqz
                          br_if $B9
                        end
                        i32.const 25734712
                        call $f64
                        local.set $l14
                        local.get $l1
                        local.get $l4
                        i32.store offset=28
                        local.get $l1
                        local.get $l14
                        i32.store offset=24
                        i32.const 3919720
                        local.get $l1
                        i32.const 24
                        i32.add
                        i32.const 2
                        call $f57
                        i32.const 0
                        i32.ne
                        local.set $l14
                      end
                      local.get $l12
                      local.get $l11
                      i32.or
                      local.set $l12
                      i32.const 1
                      i32.const 1
                      i32.const 2
                      local.get $l14
                      i32.const 1
                      i32.and
                      select
                      local.get $l6
                      i32.const 255
                      i32.and
                      i32.const 7
                      i32.ne
                      select
                      local.set $l13
                      local.get $l6
                      i32.const 251
                      i32.and
                      i32.const 10
                      i32.ne
                      local.set $l15
                      i32.const 0
                      local.set $l11
                      block $B11
                        block $B12
                          block $B13
                            local.get $l5
                            i32.const -1
                            i32.add
                            br_table $B11 $B11 $B11 $B11 $B12 $B12 $B13 $B11 $B12
                          end
                          local.get $l8
                          i32.const 1
                          i32.ne
                          local.get $l8
                          i32.const 4
                          i32.ne
                          i32.and
                          local.set $l11
                          br $B11
                        end
                        i32.const 1
                        local.set $l11
                      end
                      local.get $l13
                      i32.const 2
                      local.get $l15
                      select
                      local.set $l13
                      block $B14
                        block $B15
                          local.get $l12
                          br_if $B15
                          local.get $l6
                          i32.const -11
                          i32.add
                          i32.const 255
                          i32.and
                          i32.const 4
                          i32.lt_u
                          local.get $l6
                          i32.const -111
                          i32.add
                          i32.const 255
                          i32.and
                          i32.const 6
                          i32.lt_u
                          i32.or
                          i32.const -1
                          i32.xor
                          local.get $l7
                          i32.const 255
                          i32.and
                          i32.const 5
                          i32.ne
                          i32.or
                          local.get $l8
                          i32.const 255
                          i32.and
                          i32.const 3
                          i32.eq
                          i32.or
                          local.get $l11
                          i32.or
                          i32.const 1
                          i32.and
                          i32.eqz
                          br_if $B14
                          br $B2
                        end
                        local.get $l8
                        i32.const 3
                        i32.eq
                        local.get $l11
                        i32.or
                        i32.const 1
                        i32.and
                        br_if $B2
                      end
                      local.get $p0
                      local.get $l2
                      local.get $l10
                      i32.const 16235
                      i32.const 6
                      local.get $l13
                      local.get $l6
                      i32.const 116
                      i32.eq
                      local.tee $l8
                      select
                      i32.const 3
                      i32.const 2
                      local.get $l8
                      select
                      call $f141
                      br $B1
                    end
                    i32.const 2
                    i32.const 272129
                    i32.const 47
                    call $rm.rm_log
                    unreachable
                  end
                  i32.const 2
                  i32.const 272129
                  i32.const 47
                  call $rm.rm_log
                  unreachable
                end
                i32.const 2
                i32.const 272129
                i32.const 47
                call $rm.rm_log
                unreachable
              end
              i32.const 2
              i32.const 272129
              i32.const 47
              call $rm.rm_log
              unreachable
            end
            i32.const 2
            i32.const 272085
            i32.const 43
            call $rm.rm_log
            unreachable
          end
          i32.const 2
          i32.const 272129
          i32.const 47
          call $rm.rm_log
          unreachable
        end
        local.get $l1
        i32.const 16
        i32.add
        local.get $l5
        i32.store
        local.get $l1
        local.get $l8
        i32.store offset=12
        local.get $l1
        local.get $l6
        i32.store offset=8
        local.get $l1
        local.get $l7
        i32.store offset=4
        local.get $l1
        local.get $l4
        i32.store
        i32.const 272282
        local.get $l1
        call $f52
      end
      local.get $l9
      i32.eqz
      br_if $B0
      local.get $l9
      i32.const 40028
      i32.add
      call $f66
      br_if $B0
      local.get $l1
      local.get $l9
      i32.store offset=20
      i32.const 2578992
      local.get $l1
      i32.const 20
      i32.add
      i32.const 1
      call $f57
      local.tee $l9
      i32.eqz
      br_if $B0
      local.get $l9
      i32.const 1236
      i32.add
      call $f66
      i32.const 255
      i32.and
      local.tee $l8
      i32.const 18
      i32.gt_u
      br_if $B0
      block $B16
        local.get $l8
        i32.const -5
        i32.add
        br_table $B0 $B16 $B16 $B16 $B16 $B16 $B16 $B16 $B16 $B16 $B0 $B16
      end
      local.get $l3
      i32.const 13
      i32.add
      call $f66
      local.set $l8
      local.get $l4
      local.get $l9
      call $f142
      local.tee $l3
      i32.const 18
      i32.gt_u
      br_if $B0
      i32.const 491487
      local.get $l3
      i32.shr_u
      i32.const 1
      i32.and
      i32.eqz
      br_if $B0
      local.get $l3
      i32.load8_u offset=341080
      local.set $l3
      block $B17
        local.get $l8
        i32.const 11
        i32.ne
        br_if $B17
        local.get $l6
        i32.const 116
        i32.ne
        br_if $B17
        local.get $l7
        i32.const 5
        i32.ne
        br_if $B17
        local.get $p0
        local.get $l2
        local.get $l10
        local.get $l3
        i32.const 3255
        i32.add
        i32.const 6
        i32.const 3
        call $f141
        local.get $p0
        local.get $l2
        local.get $l10
        local.get $l3
        i32.const 3272
        i32.add
        i32.const 6
        i32.const 3
        call $f141
        br $B0
      end
      local.get $p0
      local.get $l2
      local.get $l10
      i32.const 3272
      i32.const 3255
      local.get $l14
      i32.const -1
      i32.xor
      local.get $l7
      i32.const 255
      i32.and
      i32.const 5
      i32.eq
      i32.and
      select
      local.get $l3
      i32.add
      local.get $l13
      i32.const 2
      call $f141
    end
    local.get $l1
    i32.const 64
    i32.add
    global.set $stack_pointer)

  (func $f141 (type $t22) (param $p0 i32) (param $p1 i32) (param $p2 i32) (param $p3 i32) (param $p4 i32) (param $p5 i32)
    (local $l6 i32)
    (local $l7 i32)
    (local $l8 i32)
    (local $l9 i32)
    (local $l10 i32)
    (local $l11 i32)
    (local $l12 i32)
    (local $l13 i32)
    global.get $stack_pointer
    i32.const 64
    i32.sub
    local.tee $l6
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
                        local.get $p3
                        i32.const 16235
                        i32.ne
                        br_if $B9
                        block $B10
                          block $B11
                            block $B12
                              block $B13
                                i32.const 16235
                                call $f69
                                i32.eqz
                                br_if $B13
                                i32.const 0
                                i32.load offset=341356
                                i32.const 25527208
                                i32.add
                                local.get $l6
                                i32.const 48
                                i32.add
                                i32.const 4
                                call $rm.rm_guest_read_bytes
                                br_if $B12
                                local.get $l6
                                i32.const 16235
                                i32.store offset=40
                                local.get $l6
                                local.get $l6
                                i32.load offset=48
                                i32.store offset=36
                                i32.const 0
                                i32.load offset=341356
                                i32.const 1655336
                                i32.add
                                local.get $l6
                                i32.const 36
                                i32.add
                                i32.const 2
                                i32.const 0
                                i32.const 0
                                i32.const 0
                                i32.const 0
                                local.get $l6
                                i32.const 44
                                i32.add
                                local.get $l6
                                i32.const 60
                                i32.add
                                local.get $l6
                                i32.const 48
                                i32.add
                                call $rm.rm_guest_call_fp
                                i32.const 1
                                i32.ne
                                br_if $B11
                                local.get $l6
                                i32.load offset=44
                                i32.const 24
                                i32.add
                                local.get $l6
                                i32.const 48
                                i32.add
                                i32.const 1
                                call $rm.rm_guest_read_bytes
                                br_if $B10
                                local.get $l6
                                i32.load8_u offset=48
                                i32.const 36
                                i32.eq
                                br_if $B9
                              end
                              i32.const 0
                              i32.const 269520
                              i32.const 68
                              call $rm.rm_log
                              br $B8
                            end
                            i32.const 2
                            i32.const 272129
                            i32.const 47
                            call $rm.rm_log
                            unreachable
                          end
                          i32.const 2
                          i32.const 272085
                          i32.const 43
                          call $rm.rm_log
                          unreachable
                        end
                        i32.const 2
                        i32.const 272129
                        i32.const 47
                        call $rm.rm_log
                        unreachable
                      end
                      i32.const 16
                      local.set $l7
                      i32.const 1
                      local.set $l8
                      local.get $p1
                      local.set $l9
                      i32.const 0
                      local.set $l10
                      i32.const -1
                      local.set $l11
                      loop $L14
                        local.get $l9
                        local.get $l6
                        i32.const 48
                        i32.add
                        i32.const 4
                        call $rm.rm_guest_read_bytes
                        br_if $B7
                        local.get $l6
                        i32.load offset=48
                        local.tee $l12
                        i32.const 65535
                        i32.and
                        local.get $p3
                        i32.eq
                        br_if $B8
                        local.get $l8
                        i32.const -1
                        i32.add
                        local.set $l13
                        block $B15
                          block $B16
                            local.get $l12
                            br_if $B16
                            local.get $l13
                            local.get $l13
                            local.get $l11
                            local.get $l11
                            i32.const 0
                            i32.lt_s
                            select
                            local.get $l13
                            i32.const 24
                            i32.lt_u
                            select
                            local.set $l11
                            br $B15
                          end
                          local.get $l8
                          local.get $l7
                          local.get $l13
                          i32.const 24
                          i32.lt_u
                          select
                          local.get $l7
                          local.get $l13
                          local.get $l7
                          i32.ge_s
                          select
                          local.set $l7
                        end
                        local.get $l10
                        i32.const 1
                        i32.add
                        local.set $l10
                        local.get $l9
                        i32.const 4
                        i32.add
                        local.set $l9
                        local.get $l8
                        i32.const 1
                        i32.add
                        local.tee $l8
                        i32.const 49
                        i32.ne
                        br_if $L14
                      end
                      block $B17
                        local.get $p3
                        i32.const 16235
                        i32.ne
                        br_if $B17
                        local.get $l11
                        i32.const -1
                        i32.gt_s
                        br_if $B17
                        i32.const 0
                        i32.const 269284
                        i32.const 27
                        call $rm.rm_log
                      end
                      local.get $l7
                      local.get $l11
                      local.get $l7
                      i32.const 24
                      i32.lt_s
                      select
                      local.tee $l8
                      i32.const 0
                      i32.lt_s
                      br_if $B8
                      local.get $l6
                      local.get $p2
                      i32.store offset=32
                      i32.const 0
                      i32.load offset=341356
                      i32.const 4162372
                      i32.add
                      local.get $l6
                      i32.const 32
                      i32.add
                      i32.const 1
                      i32.const 0
                      i32.const 0
                      i32.const 0
                      i32.const 0
                      local.get $l6
                      i32.const 44
                      i32.add
                      local.get $l6
                      i32.const 60
                      i32.add
                      local.get $l6
                      i32.const 48
                      i32.add
                      call $rm.rm_guest_call_fp
                      i32.const 1
                      i32.ne
                      br_if $B6
                      local.get $l6
                      local.get $l6
                      i32.load offset=44
                      local.get $p5
                      i32.rem_u
                      local.get $p4
                      i32.add
                      local.tee $l13
                      i32.const 16
                      i32.shl
                      local.get $p3
                      i32.add
                      i32.store offset=48
                      local.get $l8
                      i32.const 2
                      i32.shl
                      local.get $p1
                      i32.add
                      local.get $l6
                      i32.const 48
                      i32.add
                      i32.const 4
                      call $rm.rm_guest_write_bytes
                      br_if $B5
                      local.get $p0
                      i32.const 140
                      i32.add
                      local.tee $l9
                      local.get $l6
                      i32.const 48
                      i32.add
                      i32.const 1
                      call $rm.rm_guest_read_bytes
                      br_if $B4
                      block $B18
                        local.get $l6
                        i32.load8_u offset=48
                        br_if $B18
                        local.get $l6
                        i32.const 1
                        i32.store8 offset=48
                        local.get $l9
                        local.get $l6
                        i32.const 48
                        i32.add
                        i32.const 1
                        call $rm.rm_guest_write_bytes
                        br_if $B3
                      end
                      block $B19
                        local.get $p3
                        i32.const 16235
                        i32.ne
                        br_if $B19
                        i32.const 0
                        i32.load offset=341356
                        i32.const 25734544
                        i32.add
                        local.get $l6
                        i32.const 48
                        i32.add
                        i32.const 4
                        call $rm.rm_guest_read_bytes
                        br_if $B2
                        local.get $l6
                        i32.load offset=48
                        i32.const 164
                        i32.add
                        local.get $l6
                        i32.const 48
                        i32.add
                        i32.const 4
                        call $rm.rm_guest_read_bytes
                        br_if $B1
                        local.get $l6
                        i32.load offset=48
                        i32.const 8
                        i32.add
                        local.get $l6
                        i32.const 48
                        i32.add
                        i32.const 4
                        call $rm.rm_guest_read_bytes
                        br_if $B0
                        local.get $l6
                        local.get $l6
                        i32.load offset=48
                        i32.store
                        local.get $l6
                        local.get $l8
                        i32.store offset=4
                        local.get $l6
                        i32.const 16235
                        i32.store offset=8
                        local.get $l6
                        local.get $l13
                        i32.store offset=12
                        i32.const 272435
                        local.get $l6
                        call $f52
                        br $B8
                      end
                      local.get $l6
                      local.get $l13
                      i32.store offset=20
                      local.get $l6
                      local.get $p3
                      i32.store offset=16
                      i32.const 272462
                      local.get $l6
                      i32.const 16
                      i32.add
                      call $f52
                    end
                    local.get $l6
                    i32.const 64
                    i32.add
                    global.set $stack_pointer
                    return
                  end
                  i32.const 2
                  i32.const 272129
                  i32.const 47
                  call $rm.rm_log
                  unreachable
                end
                i32.const 2
                i32.const 272085
                i32.const 43
                call $rm.rm_log
                unreachable
              end
              i32.const 2
              i32.const 272177
              i32.const 49
              call $rm.rm_log
              unreachable
            end
            i32.const 2
            i32.const 272129
            i32.const 47
            call $rm.rm_log
            unreachable
          end
          i32.const 2
          i32.const 272177
          i32.const 49
          call $rm.rm_log
          unreachable
        end
        i32.const 2
        i32.const 272129
        i32.const 47
        call $rm.rm_log
        unreachable
      end
      i32.const 2
      i32.const 272129
      i32.const 47
      call $rm.rm_log
      unreachable
    end
    i32.const 2
    i32.const 272129
    i32.const 47
    call $rm.rm_log
    unreachable)

  (func $f142 (type $t5) (param $p0 i32) (param $p1 i32) (result i32)
    (local $l2 i32)
    (local $l3 i32)
    global.get $stack_pointer
    i32.const 16
    i32.sub
    local.tee $l2
    global.set $stack_pointer
    block $B0
      block $B1
        block $B2
          block $B3
            i32.const 0
            i32.load offset=341116
            local.tee $l3
            i32.eqz
            br_if $B3
            local.get $l3
            local.get $p0
            i32.eq
            br_if $B3
            local.get $p1
            i32.const 1236
            i32.add
            local.get $l2
            i32.const 14
            i32.add
            i32.const 1
            call $rm.rm_guest_read_bytes
            br_if $B1
            local.get $l2
            i32.load8_u offset=14
            local.set $p0
            br $B2
          end
          block $B4
            i32.const 0
            i32.load offset=341128
            local.tee $p0
            i32.const -17
            i32.add
            i32.const 2
            i32.gt_u
            br_if $B4
            local.get $p0
            i32.const -1
            i32.add
            local.set $p0
            br $B2
          end
          block $B5
            local.get $p1
            i32.const 24
            i32.add
            call $f82
            local.tee $p0
            i32.const -19
            i32.add
            i32.const -4
            i32.gt_u
            br_if $B5
            i32.const 0
            call $f44
            i32.const 16
            i32.shr_u
            i32.const -1
            i32.add
            local.set $p0
          end
          local.get $p0
          i32.const -16
          i32.add
          i32.const 3
          i32.lt_u
          br_if $B2
          block $B6
            i32.const 0
            i32.load offset=341128
            local.tee $p0
            i32.eqz
            br_if $B6
            local.get $p0
            i32.const -1
            i32.add
            local.set $p0
            br $B2
          end
          local.get $p1
          i32.const 1236
          i32.add
          local.get $l2
          i32.const 15
          i32.add
          i32.const 1
          call $rm.rm_guest_read_bytes
          br_if $B0
          local.get $l2
          i32.load8_u offset=15
          local.set $p0
        end
        local.get $l2
        i32.const 16
        i32.add
        global.set $stack_pointer
        local.get $p0
        return
      end
      i32.const 2
      i32.const 272129
      i32.const 47
      call $rm.rm_log
      unreachable
    end
    i32.const 2
    i32.const 272129
    i32.const 47
    call $rm.rm_log
    unreachable)

  (func $monnyan (type $t15) (param $p0 i32)
    (local $l1 i32)
    (local $l2 i32)
    (local $l3 i32)
    (local $l4 i32)
    (local $l5 i32)
    (local $l6 i32)
    global.get $stack_pointer
    i32.const 176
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
        i32.load offset=341356
        i32.const 25535088
        i32.add
        local.get $l1
        i32.const 16
        i32.add
        i32.const 4
        call $rm.rm_guest_read_bytes
        br_if $B1
        local.get $l1
        i32.load offset=16
        local.set $l3
        block $B2
          local.get $l2
          i32.const 360
          i32.add
          local.get $l1
          i32.const 16
          i32.add
          i32.const 4
          call $rm.rm_guest_read_bytes
          br_if $B2
          local.get $l3
          i32.eqz
          br_if $B0
          local.get $l1
          i32.load offset=16
          local.set $p0
          block $B3
            local.get $l3
            i32.const 192
            i32.add
            local.get $l1
            i32.const 16
            i32.add
            i32.const 1
            call $rm.rm_guest_read_bytes
            br_if $B3
            local.get $l1
            i32.load8_u offset=16
            i32.const 2
            i32.ne
            br_if $B0
            local.get $p0
            i32.eqz
            br_if $B0
            block $B4
              local.get $l2
              i32.const 364
              i32.add
              local.get $l1
              i32.const 16
              i32.add
              i32.const 4
              call $rm.rm_guest_read_bytes
              br_if $B4
              local.get $l1
              i32.load offset=16
              i32.const 48
              i32.ne
              br_if $B0
              block $B5
                local.get $p0
                local.get $l1
                i32.const 16
                i32.add
                i32.const 2
                call $rm.rm_guest_read_bytes
                br_if $B5
                i32.const 0
                local.set $l4
                i32.const 47
                local.set $l2
                i32.const 0
                local.set $l5
                loop $L6
                  local.get $l1
                  i32.load16_u offset=16
                  i32.const -16101
                  i32.add
                  i32.const 65535
                  i32.and
                  i32.const 31
                  i32.lt_u
                  br_if $B0
                  block $B7
                    block $B8
                      block $B9
                        block $B10
                          block $B11
                            block $B12
                              block $B13
                                block $B14
                                  local.get $l5
                                  i32.const 1
                                  i32.gt_s
                                  br_if $B14
                                  local.get $p0
                                  local.get $l1
                                  i32.const 16
                                  i32.add
                                  i32.const 4
                                  call $rm.rm_guest_read_bytes
                                  br_if $B11
                                  block $B15
                                    local.get $l1
                                    i32.load offset=16
                                    br_if $B15
                                    local.get $l1
                                    i32.const 144
                                    i32.add
                                    local.get $l5
                                    i32.const 2
                                    i32.shl
                                    i32.add
                                    local.get $p0
                                    i32.store
                                    local.get $l5
                                    i32.const 1
                                    i32.add
                                    local.set $l5
                                  end
                                  local.get $l2
                                  i32.eqz
                                  br_if $B13
                                  br $B7
                                end
                                i32.const 2
                                local.set $l5
                                local.get $l2
                                br_if $B7
                                br $B12
                              end
                              local.get $l5
                              i32.eqz
                              br_if $B0
                            end
                            i32.const 0
                            local.set $p0
                            i32.const 16101
                            local.set $l2
                            loop $L16
                              block $B17
                                local.get $l2
                                call $f69
                                i32.eqz
                                br_if $B17
                                local.get $l1
                                i32.const 16
                                i32.add
                                local.get $p0
                                i32.const 2
                                i32.shl
                                i32.add
                                local.get $l2
                                i32.store
                                local.get $p0
                                i32.const 1
                                i32.add
                                local.set $p0
                              end
                              local.get $l2
                              i32.const 1
                              i32.add
                              local.tee $l2
                              i32.const 16132
                              i32.ne
                              br_if $L16
                            end
                            local.get $p0
                            i32.eqz
                            br_if $B0
                            loop $L18
                              local.get $l1
                              local.get $l3
                              i32.store offset=152
                              i32.const 0
                              i32.load offset=341356
                              i32.const 1870592
                              i32.add
                              local.get $l1
                              i32.const 152
                              i32.add
                              i32.const 1
                              i32.const 0
                              i32.const 0
                              i32.const 0
                              i32.const 0
                              local.get $l1
                              i32.const 156
                              i32.add
                              local.get $l1
                              i32.const 172
                              i32.add
                              local.get $l1
                              i32.const 160
                              i32.add
                              call $rm.rm_guest_call_fp
                              i32.const 1
                              i32.ne
                              br_if $B10
                              local.get $l1
                              i32.load offset=156
                              local.tee $l2
                              i32.const -97
                              i32.gt_u
                              br_if $L18
                            end
                            local.get $l5
                            i32.const 1
                            i32.const 2
                            local.get $l2
                            i32.const 100
                            i32.rem_u
                            i32.const 2
                            i32.gt_u
                            select
                            local.tee $l2
                            local.get $l5
                            local.get $l2
                            i32.lt_s
                            select
                            local.tee $l2
                            i32.const 1
                            local.get $l2
                            i32.const 1
                            i32.gt_s
                            select
                            local.set $l6
                            i32.const 0
                            local.set $l5
                            loop $L19
                              local.get $l1
                              local.get $l3
                              i32.store offset=152
                              i32.const 0
                              i32.load offset=341356
                              i32.const 1870592
                              i32.add
                              local.get $l1
                              i32.const 152
                              i32.add
                              i32.const 1
                              i32.const 0
                              i32.const 0
                              i32.const 0
                              i32.const 0
                              local.get $l1
                              i32.const 156
                              i32.add
                              local.get $l1
                              i32.const 172
                              i32.add
                              local.get $l1
                              i32.const 160
                              i32.add
                              call $rm.rm_guest_call_fp
                              i32.const 1
                              i32.ne
                              br_if $B9
                              local.get $l1
                              i32.load offset=156
                              local.tee $l2
                              i32.const -1
                              local.get $p0
                              i32.rem_u
                              i32.const -1
                              i32.xor
                              i32.ge_u
                              br_if $L19
                              local.get $l1
                              i32.const 144
                              i32.add
                              local.get $l5
                              i32.const 2
                              i32.shl
                              i32.add
                              i32.load
                              local.set $l4
                              local.get $l1
                              local.get $l1
                              i32.const 16
                              i32.add
                              local.get $l2
                              local.get $p0
                              i32.rem_u
                              i32.const 2
                              i32.shl
                              i32.add
                              i32.load
                              local.tee $l2
                              i32.const 65536
                              i32.add
                              i32.store offset=160
                              local.get $l4
                              local.get $l1
                              i32.const 160
                              i32.add
                              i32.const 4
                              call $rm.rm_guest_write_bytes
                              br_if $B8
                              local.get $l1
                              local.get $l2
                              i32.store
                              i32.const 273383
                              local.get $l1
                              call $f52
                              local.get $l5
                              i32.const 1
                              i32.add
                              local.tee $l5
                              local.get $l6
                              i32.ne
                              br_if $L19
                              br $B0
                            end
                          end
                          i32.const 2
                          i32.const 272129
                          i32.const 47
                          call $rm.rm_log
                          unreachable
                        end
                        i32.const 2
                        i32.const 272085
                        i32.const 43
                        call $rm.rm_log
                        unreachable
                      end
                      i32.const 2
                      i32.const 272085
                      i32.const 43
                      call $rm.rm_log
                      unreachable
                    end
                    i32.const 2
                    i32.const 272177
                    i32.const 49
                    call $rm.rm_log
                    unreachable
                  end
                  local.get $l4
                  i32.const 1
                  i32.add
                  local.set $l4
                  local.get $l2
                  i32.const -1
                  i32.add
                  local.set $l2
                  local.get $p0
                  i32.const 4
                  i32.add
                  local.tee $p0
                  local.get $l1
                  i32.const 16
                  i32.add
                  i32.const 2
                  call $rm.rm_guest_read_bytes
                  i32.eqz
                  br_if $L6
                end
              end
              i32.const 2
              i32.const 272129
              i32.const 47
              call $rm.rm_log
              unreachable
            end
            i32.const 2
            i32.const 272129
            i32.const 47
            call $rm.rm_log
            unreachable
          end
          i32.const 2
          i32.const 272129
          i32.const 47
          call $rm.rm_log
          unreachable
        end
        i32.const 2
        i32.const 272129
        i32.const 47
        call $rm.rm_log
        unreachable
      end
      i32.const 2
      i32.const 272129
      i32.const 47
      call $rm.rm_log
      unreachable
    end
    local.get $l1
    i32.const 176
    i32.add
    global.set $stack_pointer)

  (func $price (type $t15) (param $p0 i32)
    block $B0
      block $B1
        local.get $p0
        i32.const 1
        call $rm.rm_call_arg
        i32.const -16201
        i32.add
        i32.const 33
        i32.gt_u
        br_if $B1
        local.get $p0
        i32.const 0
        call $rm.rm_call_skip
        i32.eqz
        br_if $B0
        i32.const 2
        i32.const 272051
        i32.const 33
        call $rm.rm_log
        unreachable
      end
      local.get $p0
      call $rm.rm_call_next
      i32.eqz
      br_if $B0
      i32.const 2
      i32.const 272227
      i32.const 31
      call $rm.rm_log
      unreachable
    end)

  (func $quote (type $t15) (param $p0 i32)
    (local $l1 i32)
    (local $l2 i32)
    block $B0
      block $B1
        local.get $p0
        i32.const 1
        call $rm.rm_call_arg
        local.tee $l1
        i32.const -16201
        i32.add
        i32.const 33
        i32.gt_u
        br_if $B1
        i32.const 32
        local.set $l2
        block $B2
          local.get $p0
          i32.const 2
          call $rm.rm_call_arg
          i32.const 1
          i32.ne
          br_if $B2
          local.get $p0
          i32.const 0
          call $rm.rm_call_arg
          local.get $l1
          i32.const 0
          call $f146
          local.set $l2
        end
        local.get $p0
        local.get $l2
        call $rm.rm_call_skip
        i32.eqz
        br_if $B0
        i32.const 2
        i32.const 272051
        i32.const 33
        call $rm.rm_log
        unreachable
      end
      local.get $p0
      call $rm.rm_call_next
      i32.eqz
      br_if $B0
      i32.const 2
      i32.const 272227
      i32.const 31
      call $rm.rm_log
      unreachable
    end)

  (func $f146 (type $t0) (param $p0 i32) (param $p1 i32) (param $p2 i32) (result i32)
    (local $l3 i32)
    (local $l4 i32)
    (local $l5 i32)
    global.get $stack_pointer
    i32.const 48
    i32.sub
    local.tee $l3
    global.set $stack_pointer
    block $B0
      block $B1
        block $B2
          block $B3
            local.get $p0
            i32.const 132
            i32.add
            local.get $l3
            i32.const 16
            i32.add
            i32.const 2
            call $rm.rm_guest_read_bytes
            br_if $B3
            i32.const 32
            local.set $p0
            block $B4
              local.get $p1
              i32.const -16201
              i32.add
              i32.const 33
              i32.gt_u
              br_if $B4
              local.get $l3
              i32.load16_u offset=16
              local.tee $l4
              i32.const 65533
              i32.and
              br_if $B4
              i32.const 0
              i32.load offset=341356
              i32.const 25527480
              i32.add
              local.get $l3
              i32.const 16
              i32.add
              i32.const 4
              call $rm.rm_guest_read_bytes
              br_if $B2
              local.get $l3
              i32.load offset=16
              i32.eqz
              br_if $B4
              i32.const 0
              i32.load offset=341356
              i32.const 25527352
              i32.add
              local.get $l3
              i32.const 16
              i32.add
              i32.const 4
              call $rm.rm_guest_read_bytes
              br_if $B1
              local.get $l3
              i32.load offset=16
              i32.eqz
              br_if $B4
              local.get $p1
              call $f69
              i32.eqz
              br_if $B4
              local.get $l3
              local.get $l4
              i32.store offset=36
              local.get $l3
              local.get $p1
              i32.store offset=32
              i32.const 0
              i32.load offset=341356
              i32.const 5570120
              i32.add
              local.get $l3
              i32.const 32
              i32.add
              i32.const 2
              i32.const 0
              i32.const 0
              i32.const 0
              i32.const 0
              local.get $l3
              i32.const 40
              i32.add
              local.get $l3
              i32.const 44
              i32.add
              local.get $l3
              i32.const 16
              i32.add
              call $rm.rm_guest_call_fp
              i32.const 1
              i32.ne
              br_if $B0
              local.get $l3
              i32.load offset=40
              i32.const 1
              i32.lt_s
              br_if $B4
              i32.const 16235
              call $f69
              i32.eqz
              br_if $B4
              local.get $l3
              i32.const 16
              i32.add
              i32.const 16235
              i32.const 1
              call $f46
              i32.const 0
              i32.const 4
              local.get $l3
              i32.load offset=28
              local.get $l3
              i32.load offset=24
              i32.add
              local.tee $l5
              i32.const 0
              i32.gt_s
              select
              local.set $p0
              local.get $p2
              i32.eqz
              br_if $B4
              local.get $l5
              i32.const 1
              i32.lt_s
              br_if $B4
              i32.const 32
              local.set $p0
              local.get $l3
              i32.const 16
              i32.add
              i32.const 1
              local.get $p1
              local.get $l4
              i32.const 0
              call $f47
              i32.eqz
              br_if $B4
              local.get $l3
              local.get $p1
              i32.store
              i32.const 273524
              local.get $l3
              call $f52
              i32.const 0
              local.set $p0
            end
            local.get $l3
            i32.const 48
            i32.add
            global.set $stack_pointer
            local.get $p0
            return
          end
          i32.const 2
          i32.const 272129
          i32.const 47
          call $rm.rm_log
          unreachable
        end
        i32.const 2
        i32.const 272129
        i32.const 47
        call $rm.rm_log
        unreachable
      end
      i32.const 2
      i32.const 272129
      i32.const 47
      call $rm.rm_log
      unreachable
    end
    i32.const 2
    i32.const 272085
    i32.const 43
    call $rm.rm_log
    unreachable)

  (func $shortage (type $t15) (param $p0 i32)
    (local $l1 i32)
    (local $l2 i32)
    global.get $stack_pointer
    i32.const 48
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
                  local.get $p0
                  i32.const 0
                  call $rm.rm_call_arg
                  local.tee $p0
                  i32.const 73
                  i32.add
                  local.get $l1
                  i32.const 32
                  i32.add
                  i32.const 1
                  call $rm.rm_guest_read_bytes
                  br_if $B6
                  block $B7
                    local.get $l1
                    i32.load8_u offset=32
                    local.tee $l2
                    i32.const 7
                    i32.gt_u
                    br_if $B7
                    local.get $p0
                    local.get $l2
                    i32.const 12
                    i32.mul
                    i32.add
                    i32.const 1200
                    i32.add
                    local.tee $p0
                    i32.const 2
                    i32.add
                    local.get $l1
                    i32.const 32
                    i32.add
                    i32.const 2
                    call $rm.rm_guest_read_bytes
                    br_if $B5
                    local.get $l1
                    i32.load16_u offset=32
                    i32.const 4
                    i32.ne
                    br_if $B7
                    local.get $p0
                    i32.const 4
                    i32.add
                    local.get $l1
                    i32.const 32
                    i32.add
                    i32.const 2
                    call $rm.rm_guest_read_bytes
                    br_if $B4
                    local.get $l1
                    i32.load16_u offset=32
                    i32.const -16201
                    i32.add
                    i32.const 65535
                    i32.and
                    i32.const 33
                    i32.gt_u
                    br_if $B7
                    i32.const 0
                    i32.load offset=341356
                    i32.const 25741896
                    i32.add
                    local.get $l1
                    i32.const 32
                    i32.add
                    i32.const 4
                    call $rm.rm_guest_read_bytes
                    br_if $B3
                    block $B8
                      block $B9
                        local.get $l1
                        i32.load offset=32
                        local.tee $p0
                        i32.eqz
                        br_if $B9
                        local.get $p0
                        i32.const 165
                        i32.add
                        local.get $l1
                        i32.const 32
                        i32.add
                        i32.const 1
                        call $rm.rm_guest_read_bytes
                        br_if $B2
                        local.get $l1
                        i32.load8_u offset=32
                        i32.const 7
                        i32.ne
                        br_if $B9
                        i32.const 0
                        i32.load offset=341388
                        i32.const 274672
                        i32.const 71
                        call $rm.rm_guest_write_bytes
                        i32.eqz
                        br_if $B8
                        i32.const 2
                        i32.const 272177
                        i32.const 49
                        call $rm.rm_log
                        unreachable
                      end
                      i32.const 0
                      i32.load offset=341388
                      i32.const 274592
                      i32.const 71
                      call $rm.rm_guest_write_bytes
                      br_if $B1
                    end
                    local.get $l1
                    i64.const 4294967296
                    i64.store offset=16 align=4
                    local.get $l1
                    i64.const 60129542145
                    i64.store offset=8 align=4
                    local.get $l1
                    i64.const 4
                    i64.store align=4
                    local.get $l1
                    i32.const 0
                    i32.load offset=341388
                    i32.store offset=24
                    i32.const 0
                    i32.load offset=341356
                    i32.const 6677948
                    i32.add
                    local.get $l1
                    i32.const 7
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
                    br_if $B0
                  end
                  local.get $l1
                  i32.const 48
                  i32.add
                  global.set $stack_pointer
                  return
                end
                i32.const 2
                i32.const 272129
                i32.const 47
                call $rm.rm_log
                unreachable
              end
              i32.const 2
              i32.const 272129
              i32.const 47
              call $rm.rm_log
              unreachable
            end
            i32.const 2
            i32.const 272129
            i32.const 47
            call $rm.rm_log
            unreachable
          end
          i32.const 2
          i32.const 272129
          i32.const 47
          call $rm.rm_log
          unreachable
        end
        i32.const 2
        i32.const 272129
        i32.const 47
        call $rm.rm_log
        unreachable
      end
      i32.const 2
      i32.const 272177
      i32.const 49
      call $rm.rm_log
      unreachable
    end
    i32.const 2
    i32.const 272085
    i32.const 43
    call $rm.rm_log
    unreachable)

  (func $buy (type $t15) (param $p0 i32)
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
                                      local.get $p0
                                      i32.const 0
                                      call $rm.rm_call_arg
                                      local.tee $l2
                                      i32.const 166
                                      i32.add
                                      local.get $l1
                                      i32.const 48
                                      i32.add
                                      i32.const 2
                                      call $rm.rm_guest_read_bytes
                                      br_if $B16
                                      local.get $l1
                                      i32.load16_u offset=48
                                      local.set $l3
                                      i32.const 0
                                      i32.load offset=341356
                                      i32.const 25740912
                                      i32.add
                                      local.get $l1
                                      i32.const 48
                                      i32.add
                                      i32.const 4
                                      call $rm.rm_guest_read_bytes
                                      br_if $B15
                                      local.get $l1
                                      i32.load offset=48
                                      local.set $l4
                                      local.get $l2
                                      i32.const 5
                                      i32.add
                                      local.tee $l5
                                      local.get $l1
                                      i32.const 48
                                      i32.add
                                      i32.const 1
                                      call $rm.rm_guest_read_bytes
                                      br_if $B14
                                      block $B17
                                        block $B18
                                          block $B19
                                            local.get $l1
                                            i32.load8_u offset=48
                                            i32.const 4
                                            i32.ne
                                            br_if $B19
                                            local.get $l3
                                            i32.const -16201
                                            i32.add
                                            i32.const 65535
                                            i32.and
                                            i32.const 33
                                            i32.gt_u
                                            br_if $B19
                                            local.get $l2
                                            i32.const 136
                                            i32.add
                                            local.get $l1
                                            i32.const 48
                                            i32.add
                                            i32.const 1
                                            call $rm.rm_guest_read_bytes
                                            br_if $B13
                                            local.get $l1
                                            i32.load8_u offset=48
                                            br_if $B19
                                            local.get $l4
                                            i32.eqz
                                            br_if $B19
                                            local.get $l4
                                            i32.const 27644
                                            i32.add
                                            local.get $l1
                                            i32.const 48
                                            i32.add
                                            i32.const 4
                                            call $rm.rm_guest_read_bytes
                                            br_if $B12
                                            local.get $l1
                                            i32.load offset=48
                                            i32.const 24576
                                            i32.and
                                            i32.const 8192
                                            i32.eq
                                            br_if $B18
                                          end
                                          local.get $p0
                                          call $rm.rm_call_next
                                          i32.eqz
                                          br_if $B17
                                          i32.const 2
                                          i32.const 272227
                                          i32.const 31
                                          call $rm.rm_log
                                          unreachable
                                        end
                                        local.get $l2
                                        i32.const 73
                                        i32.add
                                        local.get $l1
                                        i32.const 48
                                        i32.add
                                        i32.const 1
                                        call $rm.rm_guest_read_bytes
                                        br_if $B11
                                        i32.const 3
                                        local.set $l4
                                        block $B20
                                          local.get $l1
                                          i32.load8_u offset=48
                                          local.tee $l6
                                          i32.const 7
                                          i32.gt_u
                                          br_if $B20
                                          local.get $l2
                                          local.get $l6
                                          i32.const 12
                                          i32.mul
                                          i32.const 252
                                          i32.and
                                          i32.add
                                          i32.const 1204
                                          i32.add
                                          local.get $l1
                                          i32.const 48
                                          i32.add
                                          i32.const 2
                                          call $rm.rm_guest_read_bytes
                                          br_if $B10
                                          local.get $l1
                                          i32.load16_u offset=48
                                          local.get $l3
                                          i32.ne
                                          br_if $B20
                                          local.get $l2
                                          i32.const 1662
                                          i32.add
                                          call $f67
                                          i32.const 1
                                          i32.ne
                                          br_if $B20
                                          i32.const 3
                                          i32.const 10
                                          local.get $l2
                                          local.get $l3
                                          i32.const 1
                                          call $f146
                                          select
                                          local.set $l4
                                        end
                                        local.get $l1
                                        i32.const 0
                                        i32.store8 offset=48
                                        local.get $l2
                                        i32.const 1660
                                        i32.add
                                        local.get $l1
                                        i32.const 48
                                        i32.add
                                        i32.const 1
                                        call $rm.rm_guest_write_bytes
                                        br_if $B9
                                        local.get $l1
                                        i32.const 0
                                        i32.store offset=48
                                        local.get $l2
                                        i32.const 1672
                                        i32.add
                                        local.get $l1
                                        i32.const 48
                                        i32.add
                                        i32.const 4
                                        call $rm.rm_guest_write_bytes
                                        br_if $B8
                                        local.get $l1
                                        i32.const 1
                                        i32.store offset=48
                                        local.get $l2
                                        i32.const 160
                                        i32.add
                                        local.get $l1
                                        i32.const 48
                                        i32.add
                                        i32.const 4
                                        call $rm.rm_guest_write_bytes
                                        br_if $B7
                                        local.get $l1
                                        i32.const 1
                                        i32.store8 offset=48
                                        local.get $l5
                                        local.get $l1
                                        i32.const 48
                                        i32.add
                                        i32.const 1
                                        call $rm.rm_guest_write_bytes
                                        br_if $B6
                                        local.get $l1
                                        i32.const 4
                                        i32.store offset=40
                                        local.get $l1
                                        local.get $l2
                                        i32.store offset=36
                                        i32.const 0
                                        i32.load offset=341356
                                        i32.const 6671300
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
                                        br_if $B5
                                        local.get $l1
                                        i32.const 0
                                        i32.store offset=32
                                        local.get $l1
                                        local.get $l2
                                        i32.const 60
                                        i32.add
                                        i32.store offset=28
                                        i32.const 0
                                        i32.load offset=341356
                                        i32.const 5565632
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
                                        br_if $B4
                                        local.get $l1
                                        local.get $l2
                                        i32.store offset=24
                                        i32.const 0
                                        i32.load offset=341356
                                        i32.const 7534204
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
                                        br_if $B3
                                        local.get $l1
                                        local.get $l2
                                        i32.store offset=20
                                        i32.const 0
                                        i32.load offset=341356
                                        i32.const 7532860
                                        i32.add
                                        local.get $l1
                                        i32.const 20
                                        i32.add
                                        i32.const 1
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
                                        local.get $l4
                                        i32.store offset=16
                                        local.get $l1
                                        i32.const 0
                                        i32.store offset=12
                                        i32.const 0
                                        i32.load offset=341356
                                        i32.const 5567072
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
                                        local.get $p0
                                        i32.const 0
                                        call $rm.rm_call_skip
                                        br_if $B0
                                      end
                                      local.get $l1
                                      i32.const 64
                                      i32.add
                                      global.set $stack_pointer
                                      return
                                    end
                                    i32.const 2
                                    i32.const 272129
                                    i32.const 47
                                    call $rm.rm_log
                                    unreachable
                                  end
                                  i32.const 2
                                  i32.const 272129
                                  i32.const 47
                                  call $rm.rm_log
                                  unreachable
                                end
                                i32.const 2
                                i32.const 272129
                                i32.const 47
                                call $rm.rm_log
                                unreachable
                              end
                              i32.const 2
                              i32.const 272129
                              i32.const 47
                              call $rm.rm_log
                              unreachable
                            end
                            i32.const 2
                            i32.const 272129
                            i32.const 47
                            call $rm.rm_log
                            unreachable
                          end
                          i32.const 2
                          i32.const 272129
                          i32.const 47
                          call $rm.rm_log
                          unreachable
                        end
                        i32.const 2
                        i32.const 272129
                        i32.const 47
                        call $rm.rm_log
                        unreachable
                      end
                      i32.const 2
                      i32.const 272177
                      i32.const 49
                      call $rm.rm_log
                      unreachable
                    end
                    i32.const 2
                    i32.const 272177
                    i32.const 49
                    call $rm.rm_log
                    unreachable
                  end
                  i32.const 2
                  i32.const 272177
                  i32.const 49
                  call $rm.rm_log
                  unreachable
                end
                i32.const 2
                i32.const 272177
                i32.const 49
                call $rm.rm_log
                unreachable
              end
              i32.const 2
              i32.const 272085
              i32.const 43
              call $rm.rm_log
              unreachable
            end
            i32.const 2
            i32.const 272085
            i32.const 43
            call $rm.rm_log
            unreachable
          end
          i32.const 2
          i32.const 272085
          i32.const 43
          call $rm.rm_log
          unreachable
        end
        i32.const 2
        i32.const 272085
        i32.const 43
        call $rm.rm_log
        unreachable
      end
      i32.const 2
      i32.const 272085
      i32.const 43
      call $rm.rm_log
      unreachable
    end
    i32.const 2
    i32.const 272051
    i32.const 33
    call $rm.rm_log
    unreachable)

  (func $list_songs (type $t15) (param $p0 i32)
    (local $l1 i32)
    (local $l2 i32)
    (local $l3 i32)
    (local $l4 i32)
    (local $l5 i32)
    (local $l6 i32)
    (local $l7 i32)
    (local $l8 i32)
    global.get $stack_pointer
    i32.const 80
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
                        local.get $p0
                        i32.const 0
                        call $rm.rm_call_arg
                        local.tee $l2
                        i32.const 152
                        i32.add
                        local.get $l1
                        i32.const 16
                        i32.add
                        i32.const 4
                        call $rm.rm_guest_read_bytes
                        br_if $B9
                        local.get $l1
                        i32.load offset=16
                        local.set $l3
                        local.get $l2
                        i32.const 80
                        i32.add
                        local.tee $l4
                        local.get $l1
                        i32.const 16
                        i32.add
                        i32.const 2
                        call $rm.rm_guest_read_bytes
                        br_if $B8
                        local.get $l1
                        i32.load16_u offset=16
                        local.set $l5
                        local.get $l2
                        i32.const 132
                        i32.add
                        local.get $l1
                        i32.const 16
                        i32.add
                        i32.const 2
                        call $rm.rm_guest_read_bytes
                        br_if $B7
                        local.get $l1
                        i32.load16_u offset=16
                        local.set $l6
                        block $B10
                          local.get $p0
                          call $rm.rm_call_result
                          i32.const 1
                          i32.ne
                          br_if $B10
                          local.get $l3
                          i32.eqz
                          br_if $B10
                          local.get $l5
                          i32.const 8
                          i32.lt_u
                          br_if $B10
                          local.get $l2
                          i32.const 74
                          i32.add
                          local.get $l1
                          i32.const 16
                          i32.add
                          i32.const 1
                          call $rm.rm_guest_read_bytes
                          br_if $B6
                          local.get $l1
                          i32.load8_u offset=16
                          i32.const 8
                          i32.ne
                          br_if $B10
                          local.get $l6
                          i32.const 65533
                          i32.and
                          br_if $B10
                          local.get $l3
                          i32.const 100
                          i32.add
                          local.get $l1
                          i32.const 16
                          i32.add
                          i32.const 4
                          call $rm.rm_guest_read_bytes
                          br_if $B5
                          local.get $l1
                          i32.load offset=16
                          local.tee $l7
                          i32.const -223
                          i32.add
                          i32.const -150
                          i32.lt_u
                          br_if $B10
                          local.get $l5
                          i32.const 222
                          i32.gt_u
                          br_if $B10
                          local.get $l1
                          i32.const 0
                          i32.store16 offset=48
                          local.get $l1
                          i64.const 0
                          i64.store offset=40
                          local.get $l1
                          i64.const 0
                          i64.store offset=32
                          local.get $l1
                          i64.const 0
                          i64.store offset=24
                          local.get $l1
                          i64.const 0
                          i64.store offset=16
                          local.get $l5
                          local.set $l3
                          local.get $l2
                          i32.const 174
                          i32.add
                          local.tee $l8
                          local.set $p0
                          loop $L11
                            local.get $p0
                            local.get $l1
                            i32.const 64
                            i32.add
                            i32.const 2
                            call $rm.rm_guest_read_bytes
                            br_if $B4
                            block $B12
                              local.get $l1
                              i32.load16_u offset=64
                              local.tee $l6
                              i32.const -16201
                              i32.add
                              i32.const 65535
                              i32.and
                              i32.const 33
                              i32.gt_u
                              br_if $B12
                              local.get $l1
                              i32.const 16
                              i32.add
                              local.get $l6
                              i32.add
                              i32.const -16201
                              i32.add
                              i32.const 1
                              i32.store8
                            end
                            local.get $p0
                            i32.const 2
                            i32.add
                            local.set $p0
                            local.get $l3
                            i32.const -1
                            i32.add
                            local.tee $l3
                            br_if $L11
                          end
                          local.get $l2
                          i32.const 686
                          i32.add
                          local.set $l6
                          i32.const 0
                          local.set $p0
                          loop $L13
                            block $B14
                              local.get $l1
                              i32.const 16
                              i32.add
                              local.get $p0
                              i32.add
                              i32.load8_u
                              br_if $B14
                              local.get $p0
                              i32.const 16201
                              i32.add
                              local.tee $l3
                              call $f69
                              i32.eqz
                              br_if $B14
                              local.get $l1
                              local.get $l3
                              i32.store16 offset=64
                              local.get $l8
                              local.get $l5
                              i32.const 1
                              i32.shl
                              local.tee $l3
                              i32.add
                              local.get $l1
                              i32.const 64
                              i32.add
                              i32.const 2
                              call $rm.rm_guest_write_bytes
                              br_if $B2
                              local.get $l1
                              local.get $l7
                              local.get $p0
                              i32.add
                              i32.store16 offset=64
                              local.get $l6
                              local.get $l3
                              i32.add
                              local.get $l1
                              i32.const 64
                              i32.add
                              i32.const 2
                              call $rm.rm_guest_write_bytes
                              br_if $B1
                              local.get $l5
                              i32.const 1
                              i32.add
                              local.set $l5
                            end
                            local.get $p0
                            i32.const 1
                            i32.add
                            local.tee $p0
                            i32.const 34
                            i32.ne
                            br_if $L13
                          end
                          local.get $l4
                          local.get $l1
                          i32.const 64
                          i32.add
                          i32.const 2
                          call $rm.rm_guest_read_bytes
                          br_if $B3
                          local.get $l5
                          local.get $l1
                          i32.load16_u offset=64
                          i32.eq
                          br_if $B10
                          local.get $l1
                          i32.const 3
                          i32.store offset=12
                          local.get $l1
                          local.get $l5
                          i32.store offset=8
                          local.get $l1
                          local.get $l2
                          i32.const 60
                          i32.add
                          i32.store offset=4
                          i32.const 0
                          i32.load offset=341356
                          i32.const 5566004
                          i32.add
                          local.get $l1
                          i32.const 4
                          i32.add
                          i32.const 3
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
                          br_if $B0
                        end
                        local.get $l1
                        i32.const 80
                        i32.add
                        global.set $stack_pointer
                        return
                      end
                      i32.const 2
                      i32.const 272129
                      i32.const 47
                      call $rm.rm_log
                      unreachable
                    end
                    i32.const 2
                    i32.const 272129
                    i32.const 47
                    call $rm.rm_log
                    unreachable
                  end
                  i32.const 2
                  i32.const 272129
                  i32.const 47
                  call $rm.rm_log
                  unreachable
                end
                i32.const 2
                i32.const 272129
                i32.const 47
                call $rm.rm_log
                unreachable
              end
              i32.const 2
              i32.const 272129
              i32.const 47
              call $rm.rm_log
              unreachable
            end
            i32.const 2
            i32.const 272129
            i32.const 47
            call $rm.rm_log
            unreachable
          end
          i32.const 2
          i32.const 272129
          i32.const 47
          call $rm.rm_log
          unreachable
        end
        i32.const 2
        i32.const 272177
        i32.const 49
        call $rm.rm_log
        unreachable
      end
      i32.const 2
      i32.const 272177
      i32.const 49
      call $rm.rm_log
      unreachable
    end
    i32.const 2
    i32.const 272085
    i32.const 43
    call $rm.rm_log
    unreachable)

;; 允许免素材版本的武器订单、扣费和余额回调
  (func $weapon_order (type $t15) (param $p0 i32)
    (local $l1 i32)
    block $B0
      block $B1
        block $B2
          local.get $p0
          i32.const 0
          call $rm.rm_call_arg
          local.tee $l1
          i32.eqz
          br_if $B2
          i32.const 0
          i32.load offset=341392
          br_if $B2
          call $f151
          i32.eqz
          br_if $B2
          local.get $l1
          i32.const 341396
          call $f152
          br_if $B1
        end
        local.get $p0
        call $rm.rm_call_next
        i32.eqz
        br_if $B0
        i32.const 2
        i32.const 272227
        i32.const 31
        call $rm.rm_log
        unreachable
      end
      i32.const 0
      local.get $l1
      i32.store offset=341392
      local.get $p0
      call $rm.rm_call_next
      local.set $p0
      i32.const 0
      i32.const 0
      i32.store8 offset=341420
      i32.const 0
      i32.const 0
      i32.store offset=341392
      local.get $p0
      i32.eqz
      br_if $B0
      i32.const 2
      i32.const 270598
      i32.const 18
      call $rm.rm_log
      unreachable
    end)

  (func $f151 (type $t8) (result i32)
    (local $l0 i32)
    (local $l1 i32)
    (local $l2 i32)
    global.get $stack_pointer
    i32.const 16
    i32.sub
    local.tee $l0
    global.set $stack_pointer
    i32.const 0
    local.set $l1
    block $B0
      block $B1
        i32.const 0
        i32.load offset=341356
        i32.const 5570240
        i32.add
        local.get $l0
        i32.const 8
        i32.add
        i32.const 4
        call $rm.rm_guest_read_bytes
        br_if $B1
        block $B2
          block $B3
            local.get $l0
            i32.load offset=8
            local.tee $l2
            i32.const -486538487
            i32.eq
            br_if $B3
            local.get $l2
            i32.const -476053249
            i32.eq
            br_if $B3
            local.get $l2
            i32.const -486538265
            i32.ne
            br_if $B2
          end
          i32.const 0
          i32.load offset=341356
          i32.const 5570416
          i32.add
          local.get $l0
          i32.const 12
          i32.add
          i32.const 4
          call $rm.rm_guest_read_bytes
          br_if $B0
          local.get $l0
          i32.load offset=12
          i32.const -486539263
          i32.eq
          local.set $l1
        end
        local.get $l0
        i32.const 16
        i32.add
        global.set $stack_pointer
        local.get $l1
        return
      end
      i32.const 2
      i32.const 272129
      i32.const 47
      call $rm.rm_log
      unreachable
    end
    i32.const 2
    i32.const 272129
    i32.const 47
    call $rm.rm_log
    unreachable)

  (func $f152 (type $t5) (param $p0 i32) (param $p1 i32) (result i32)
    (local $l2 i32)
    (local $l3 i32)
    (local $l4 i32)
    (local $l5 i32)
    (local $l6 i32)
    global.get $stack_pointer
    i32.const 16
    i32.sub
    local.tee $l2
    global.set $stack_pointer
    block $B0
      block $B1
        block $B2
          block $B3
            block $B4
              local.get $p0
              i32.const 68
              i32.add
              local.get $l2
              i32.const 12
              i32.add
              i32.const 1
              call $rm.rm_guest_read_bytes
              br_if $B4
              i32.const 0
              local.set $l3
              block $B5
                local.get $l2
                i32.load8_u offset=12
                local.tee $l4
                i32.const 7
                i32.gt_u
                br_if $B5
                local.get $p0
                local.get $l4
                i32.const 48
                i32.mul
                i32.add
                i32.const 10452
                i32.add
                local.tee $p0
                local.get $l2
                i32.const 12
                i32.add
                i32.const 4
                call $rm.rm_guest_read_bytes
                br_if $B3
                local.get $l2
                i32.load offset=12
                br_if $B5
                local.get $p0
                i32.const 4
                i32.add
                local.get $l2
                i32.const 12
                i32.add
                i32.const 4
                call $rm.rm_guest_read_bytes
                br_if $B2
                local.get $l2
                i32.load offset=12
                br_if $B5
                local.get $p0
                i32.const 8
                i32.add
                local.get $l2
                i32.const 12
                i32.add
                i32.const 4
                call $rm.rm_guest_read_bytes
                br_if $B1
                local.get $l2
                i32.load offset=12
                br_if $B5
                local.get $p0
                i32.const 12
                i32.add
                local.get $l2
                i32.const 12
                i32.add
                i32.const 4
                call $rm.rm_guest_read_bytes
                br_if $B0
                local.get $l2
                i32.load offset=12
                br_if $B5
                local.get $p0
                i32.const 36
                i32.add
                call $f65
                br_if $B5
                local.get $p0
                i32.const 40
                i32.add
                call $f65
                br_if $B5
                local.get $p0
                i32.const 44
                i32.add
                call $f65
                br_if $B5
                local.get $p0
                i32.const 16
                i32.add
                local.get $p1
                i32.const 4
                i32.add
                i32.const 20
                call $f83
                local.get $p1
                i32.load16_u offset=10
                local.tee $p0
                i32.const 255
                i32.gt_u
                br_if $B5
                local.get $p1
                i32.load16_u offset=8
                local.tee $l4
                i32.eqz
                local.get $p0
                i32.eqz
                i32.xor
                br_if $B5
                i32.const 0
                local.set $l3
                local.get $p1
                i32.load16_u offset=14
                local.tee $p0
                i32.const 255
                i32.gt_u
                br_if $B5
                local.get $p1
                i32.load16_u offset=12
                local.tee $l5
                i32.eqz
                local.tee $l6
                local.get $p0
                i32.const 0
                i32.ne
                i32.xor
                i32.eqz
                br_if $B5
                local.get $l4
                local.get $l5
                i32.ne
                local.get $l6
                i32.or
                i32.eqz
                br_if $B5
                local.get $p1
                i32.load16_u offset=18
                local.tee $l6
                i32.const 255
                i32.gt_u
                br_if $B5
                local.get $p1
                i32.load16_u offset=16
                local.tee $p0
                i32.eqz
                local.get $l6
                i32.eqz
                i32.xor
                br_if $B5
                block $B6
                  local.get $p0
                  i32.eqz
                  br_if $B6
                  local.get $l4
                  local.get $p0
                  i32.eq
                  br_if $B5
                  local.get $l5
                  local.get $p0
                  i32.eq
                  br_if $B5
                end
                local.get $p1
                i32.load16_u offset=22
                local.tee $l6
                i32.const 255
                i32.gt_u
                br_if $B5
                local.get $p1
                i32.load16_u offset=20
                local.tee $p1
                i32.eqz
                local.get $l6
                i32.eqz
                i32.xor
                br_if $B5
                block $B7
                  local.get $p1
                  i32.eqz
                  br_if $B7
                  local.get $l4
                  local.get $p1
                  i32.eq
                  br_if $B5
                  local.get $l5
                  local.get $p1
                  i32.eq
                  br_if $B5
                  local.get $p0
                  local.get $p1
                  i32.eq
                  br_if $B5
                end
                local.get $l4
                i32.const 0
                i32.ne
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
            i32.const 272129
            i32.const 47
            call $rm.rm_log
            unreachable
          end
          i32.const 2
          i32.const 272129
          i32.const 47
          call $rm.rm_log
          unreachable
        end
        i32.const 2
        i32.const 272129
        i32.const 47
        call $rm.rm_log
        unreachable
      end
      i32.const 2
      i32.const 272129
      i32.const 47
      call $rm.rm_log
      unreachable
    end
    i32.const 2
    i32.const 272129
    i32.const 47
    call $rm.rm_log
    unreachable)

  (func $weapon_spend (type $t15) (param $p0 i32)
    (local $l1 i32)
    (local $l2 i32)
    (local $l3 i32)
    (local $l4 i32)
    (local $l5 i32)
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
        i32.const 0
        i32.load offset=341356
        i32.const 25788280
        i32.add
        local.get $l1
        i32.const 24
        i32.add
        i32.const 4
        call $rm.rm_guest_read_bytes
        br_if $B1
        block $B2
          block $B3
            block $B4
              local.get $l2
              i32.eqz
              br_if $B4
              local.get $l2
              i32.const 0
              i32.load offset=341392
              i32.ne
              br_if $B4
              i32.const 0
              i32.load8_u offset=341420
              i32.const 1
              i32.and
              br_if $B4
              local.get $l1
              i32.load offset=24
              local.set $l3
              local.get $l2
              i32.const 92
              i32.add
              local.get $l1
              i32.const 24
              i32.add
              i32.const 2
              call $rm.rm_guest_read_bytes
              br_if $B0
              local.get $l1
              i32.load16_u offset=24
              br_if $B4
              call $f151
              i32.eqz
              br_if $B4
              local.get $l2
              local.get $l1
              i32.const 24
              i32.add
              call $f152
              i32.eqz
              br_if $B4
              local.get $l1
              i32.load8_u offset=28
              i32.const 0
              i32.load8_u offset=341400
              i32.ne
              br_if $B4
              local.get $l1
              i32.load8_u offset=29
              i32.const 0
              i32.load8_u offset=341401
              i32.ne
              br_if $B4
              local.get $l1
              i32.load8_u offset=30
              i32.const 0
              i32.load8_u offset=341402
              i32.ne
              br_if $B4
              local.get $l1
              i32.load8_u offset=31
              i32.const 0
              i32.load8_u offset=341403
              i32.ne
              br_if $B4
              local.get $l1
              i32.load8_u offset=32
              i32.const 0
              i32.load8_u offset=341404
              i32.ne
              br_if $B4
              local.get $l1
              i32.load8_u offset=33
              i32.const 0
              i32.load8_u offset=341405
              i32.ne
              br_if $B4
              local.get $l1
              i32.load8_u offset=34
              i32.const 0
              i32.load8_u offset=341406
              i32.ne
              br_if $B4
              local.get $l1
              i32.load8_u offset=35
              i32.const 0
              i32.load8_u offset=341407
              i32.ne
              br_if $B4
              local.get $l1
              i32.load8_u offset=36
              i32.const 0
              i32.load8_u offset=341408
              i32.ne
              br_if $B4
              local.get $l1
              i32.load8_u offset=37
              i32.const 0
              i32.load8_u offset=341409
              i32.ne
              br_if $B4
              local.get $l1
              i32.load8_u offset=38
              i32.const 0
              i32.load8_u offset=341410
              i32.ne
              br_if $B4
              local.get $l1
              i32.load8_u offset=39
              i32.const 0
              i32.load8_u offset=341411
              i32.ne
              br_if $B4
              local.get $l1
              i32.load8_u offset=40
              i32.const 0
              i32.load8_u offset=341412
              i32.ne
              br_if $B4
              local.get $l1
              i32.load8_u offset=41
              i32.const 0
              i32.load8_u offset=341413
              i32.ne
              br_if $B4
              local.get $l1
              i32.load8_u offset=42
              i32.const 0
              i32.load8_u offset=341414
              i32.ne
              br_if $B4
              local.get $l1
              i32.load8_u offset=43
              i32.const 0
              i32.load8_u offset=341415
              i32.ne
              br_if $B4
              local.get $l1
              i32.load8_u offset=44
              i32.const 0
              i32.load8_u offset=341416
              i32.ne
              br_if $B4
              local.get $l1
              i32.load8_u offset=45
              i32.const 0
              i32.load8_u offset=341417
              i32.ne
              br_if $B4
              local.get $l1
              i32.load8_u offset=46
              i32.const 0
              i32.load8_u offset=341418
              i32.ne
              br_if $B4
              local.get $l1
              i32.load8_u offset=47
              i32.const 0
              i32.load8_u offset=341419
              i32.ne
              br_if $B4
              local.get $l3
              i32.eqz
              br_if $B4
              local.get $l3
              i32.const 36
              i32.add
              local.tee $l2
              call $f65
              local.get $l1
              i32.load offset=28
              i32.ge_u
              br_if $B3
            end
            local.get $p0
            call $rm.rm_call_next
            i32.eqz
            br_if $B2
            i32.const 2
            i32.const 272227
            i32.const 31
            call $rm.rm_log
            unreachable
          end
          local.get $l2
          call $f65
          local.set $l4
          local.get $l1
          local.get $l3
          i32.store offset=16
          local.get $l1
          i32.const 0
          local.get $l1
          i32.load offset=28
          i32.sub
          i32.store offset=20
          i32.const 5386576
          local.get $l1
          i32.const 16
          i32.add
          i32.const 2
          call $f57
          drop
          i32.const 0
          local.get $l2
          call $f65
          local.tee $l2
          local.get $l4
          local.get $l1
          i32.load offset=28
          local.tee $l5
          i32.sub
          local.tee $l3
          i32.eq
          i32.store8 offset=341420
          block $B5
            local.get $l2
            local.get $l3
            i32.ne
            br_if $B5
            local.get $l1
            local.get $l5
            i32.store
            i32.const 272480
            local.get $l1
            call $f52
          end
          local.get $p0
          i32.const 0
          call $f76
        end
        local.get $l1
        i32.const 48
        i32.add
        global.set $stack_pointer
        return
      end
      i32.const 2
      i32.const 272129
      i32.const 47
      call $rm.rm_log
      unreachable
    end
    i32.const 2
    i32.const 272129
    i32.const 47
    call $rm.rm_log
    unreachable)

  (func $weapon_balance (type $t15) (param $p0 i32)
    (local $l1 i32)
    (local $l2 i32)
    (local $l3 i32)
    block $B0
      i32.const 0
      i32.load8_u offset=341420
      i32.const 1
      i32.ne
      br_if $B0
      local.get $p0
      i32.const 0
      call $rm.rm_call_arg
      local.set $l1
      local.get $p0
      call $rm.rm_call_result
      local.set $l2
      local.get $l1
      i32.eqz
      br_if $B0
      block $B1
        block $B2
          local.get $l1
          i32.const 0
          i32.load16_u offset=341404
          i32.ne
          br_if $B2
          local.get $l2
          i32.const 0
          i32.load16_u offset=341406
          local.tee $l3
          i32.ge_u
          br_if $B1
        end
        block $B3
          local.get $l1
          i32.const 0
          i32.load16_u offset=341408
          i32.ne
          br_if $B3
          local.get $l2
          i32.const 0
          i32.load16_u offset=341410
          local.tee $l3
          i32.ge_u
          br_if $B1
        end
        block $B4
          local.get $l1
          i32.const 0
          i32.load16_u offset=341412
          i32.ne
          br_if $B4
          local.get $l2
          i32.const 0
          i32.load16_u offset=341414
          local.tee $l3
          i32.ge_u
          br_if $B1
        end
        local.get $l1
        i32.const 0
        i32.load16_u offset=341416
        i32.ne
        br_if $B0
        local.get $l2
        i32.const 0
        i32.load16_u offset=341418
        local.tee $l3
        i32.lt_u
        br_if $B0
      end
      local.get $p0
      local.get $l2
      local.get $l3
      i32.sub
      call $rm.rm_call_set_result
      i32.eqz
      br_if $B0
      i32.const 2
      i32.const 272011
      i32.const 39
      call $rm.rm_log
      unreachable
    end)
