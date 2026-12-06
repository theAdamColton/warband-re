// Reconstructed rglPriority_selector: server-side replication priority selector.
// Picks which Network_prioritized_object candidates to replicate into a packet,
// bounded by a byte budget. Field offsets verified against mb_warband_linux 1.174.

#ifndef WBRE_RGL_PRIORITY_SELECTOR_H
#define WBRE_RGL_PRIORITY_SELECTOR_H

#include "rgl_random.h"

// One replicated network object: priority (float) and replicated byte size.
struct Network_prioritized_object
{
    int m_0;          // 0x00
    float m_priority; // 0x04
    int m_size;       // 0x08
    int m_12;         // 0x0C
};

template <class T> class rglPriority_selector
{
  public:
    // Select candidates in [begin, end) whose total size fits under max_size,
    // appending them to m_selected (bounded by m_num_selected). Randomised
    // pivot selection splits the range when the budget is exceeded.
    // WBRE_WIP _ZN20rglPriority_selectorI26Network_prioritized_objectE24select_top_with_size_auxERKiS3_S3_: DIFF under the plain-pointee checker (seed=0x1e1beb84b9453c62 run #7: target writes the this page, ours does not); was EQUIV: same logic/branches/offsets; GCC 5.4 allocates 4 callee-saved regs (target uses 6, keeps pivot-prio ptr in r12) and schedules the scan-loop swap tail differently; identical semantics incl. NaN float ordering
    void select_top_with_size_aux(int const &max_size, int const &begin, int const &end)
    {
        if (end <= begin)
            return;

        int count = end - begin;
        int offset = 0;
        if (count != 1)
        {
            vc_rand_seed = vc_rand_seed * 0x343fd + 0x269ec3;
            int r = (int)((vc_rand_seed >> 16) & 0x7fff);
            offset = r % count;
        }
        int pivot_id = m_candidates[begin + offset];
        float pivot_prio = m_objects[pivot_id].m_priority;
        int i = end - 1;
        int lo = begin;
        int local_4c = begin;
        bool swapped = false;
        bool strict = true;
        int acc = 0;

        while (i >= lo)
        {
            int id = m_candidates[i];
            float prio = m_objects[id].m_priority;
            if (pivot_prio > prio)
            {
                int id_lo = m_candidates[lo];
                if (!(pivot_prio > m_objects[id_lo].m_priority))
                {
                    m_candidates[lo] = id;
                    m_candidates[i] = id_lo;
                    i--;
                    acc += m_objects[id_lo].m_size;
                }
                swapped = true;
                lo++;
            }
            else
            {
                if (pivot_prio != prio)
                    strict = false;
                i--;
                acc += m_objects[id].m_size;
            }
        }
        if (swapped)
            local_4c = lo;

        if (acc > max_size)
        {
            if (strict && begin == lo)
            {
                if (lo >= end)
                    return;
                int cv = m_candidates[lo];
                int acc2 = m_objects[cv].m_size;
                if (acc2 >= max_size)
                    return;
                int nsel = m_num_selected;
                int lim = lo - nsel;
                do
                {
                    m_selected[nsel] = cv;
                    m_num_selected = ++nsel;
                    if (lim + nsel >= end)
                        break;
                    cv = m_candidates[lim + nsel];
                    acc2 += m_objects[cv].m_size;
                    if (acc2 >= max_size)
                        return;
                } while (true);
            }
            else
            {
                if (end <= lo)
                    return;

                count = end - lo;
                offset = 0;
                if (count != 1)
                {
                    vc_rand_seed = vc_rand_seed * 0x343fd + 0x269ec3;
                    int r = (int)((vc_rand_seed >> 16) & 0x7fff);
                    offset = r % count;
                }
                int local_48 = lo;
                pivot_id = m_candidates[lo + offset];
                pivot_prio = m_objects[pivot_id].m_priority;
                i = end - 1;
                int lo2 = lo;
                swapped = false;
                strict = true;
                acc = 0;

                while (i >= lo2)
                {
                    int id = m_candidates[i];
                    float prio = m_objects[id].m_priority;
                    if (pivot_prio > prio)
                    {
                        int id_lo = m_candidates[lo2];
                        if (!(pivot_prio > m_objects[id_lo].m_priority))
                        {
                            m_candidates[lo2] = id;
                            m_candidates[i] = id_lo;
                            i--;
                            acc += m_objects[id_lo].m_size;
                        }
                        swapped = true;
                        lo2++;
                    }
                    else
                    {
                        if (pivot_prio != prio)
                            strict = false;
                        i--;
                        acc += m_objects[id].m_size;
                    }
                }
                if (swapped)
                    local_48 = lo2;

                if (acc > max_size)
                {
                    if (lo2 != lo && !strict)
                    {
                        if (lo >= end)
                            return;
                        int cv = m_candidates[lo];
                        int acc2 = m_objects[cv].m_size;
                        if (acc2 >= max_size)
                            return;
                        int nsel = m_num_selected;
                        int lim = lo - nsel;
                        do
                        {
                            m_selected[nsel] = cv;
                            m_num_selected = ++nsel;
                            if (lim + nsel >= end)
                                break;
                            cv = m_candidates[lim + nsel];
                            acc2 += m_objects[cv].m_size;
                            if (acc2 >= max_size)
                                return;
                        } while (true);
                    }
                    else
                    {
                        select_top_with_size_aux(max_size, local_48, end);
                    }
                }
                else
                {
                    if (lo2 < end)
                    {
                        int j = lo2;
                        int nsel = m_num_selected;
                        do
                        {
                            m_selected[nsel] = m_candidates[j];
                            m_num_selected = ++nsel;
                            j++;
                        } while (j < end);
                    }
                    int thr = (int)((float)max_size * 0.9f);
                    int lim100 = max_size - 100;
                    if (thr > lim100)
                        thr = lim100;
                    if (acc < thr && end - lo > 1)
                    {
                        int newmax = max_size - acc;
                        select_top_with_size_aux(newmax, local_4c, local_48);
                        return;
                    }
                    if (lo2 > lo)
                    {
                        int cv = m_candidates[lo];
                        acc += m_objects[cv].m_size;
                        if (acc >= max_size)
                            return;
                        int nsel = m_num_selected;
                        int lim = lo2 + nsel - lo;
                        int off = lo - nsel;
                        do
                        {
                            m_selected[nsel] = cv;
                            m_num_selected = ++nsel;
                            if (nsel == lim)
                                break;
                            cv = m_candidates[off + nsel];
                            acc += m_objects[cv].m_size;
                            if (acc >= max_size)
                                return;
                        } while (true);
                    }
                }
            }
        }
        else
        {
            if (lo < end)
            {
                int j = lo;
                int nsel = m_num_selected;
                do
                {
                    m_selected[nsel] = m_candidates[j];
                    m_num_selected = ++nsel;
                    j++;
                } while (j < end);
            }
            int thr = (int)((float)max_size * 0.9f);
            int lim100 = max_size - 100;
            if (thr > lim100)
                thr = lim100;
            if (acc < thr && end - begin > 1)
            {
                int newmax = max_size - acc;
                select_top_with_size_aux(newmax, begin, local_4c);
                return;
            }
            if (lo > begin)
            {
                int cv = m_candidates[begin];
                acc += m_objects[cv].m_size;
                if (acc >= max_size)
                    return;
                int nsel = m_num_selected;
                int lim = lo + nsel - begin;
                int off = begin - nsel;
                do
                {
                    m_selected[nsel] = cv;
                    m_num_selected = ++nsel;
                    if (nsel == lim)
                        break;
                    cv = m_candidates[off + nsel];
                    acc += m_objects[cv].m_size;
                    if (acc >= max_size)
                        return;
                } while (true);
            }
        }
    }

  private:
    int m_candidates[10000]; // 0x00000: candidate object ids, [begin, end)
    T m_objects[10000];      // 0x09C40: object table, indexed by candidate id
    int m_pad_30d40;         // 0x30D40
    int m_selected[10000];   // 0x30D44: selected object ids output
    int m_num_selected;      // 0x3A984: number of selected objects
};

template class rglPriority_selector<Network_prioritized_object>;

#endif // WBRE_RGL_PRIORITY_SELECTOR_H