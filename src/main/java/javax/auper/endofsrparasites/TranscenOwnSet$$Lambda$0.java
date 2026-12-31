package javax.auper.endofsrparasites;

import java.util.AbstractSet;
import java.util.Iterator;





final class TranscenOwnSet$$Lambda$0<E> extends AbstractSet<E>
{
    private static final Object PRESENT = new Object();
    private final TranscenOwnMap$$Lambda$0<E, Object> map;

    TranscenOwnSet$$Lambda$0()
    {
        this.map = new TranscenOwnMap$$Lambda$0<E, Object>();
    }

    TranscenOwnSet$$Lambda$0(int initialCapacity)
    {
        this.map = new TranscenOwnMap$$Lambda$0<E, Object>(initialCapacity);
    }

    @Override
    public final int size()
    {
        return map.size();
    }

    @Override
    public final boolean isEmpty()
    {
        return map.isEmpty();
    }

    @Override
    public final boolean contains(Object o)
    {
        return map.containsKey(o);
    }

    @Override
    public final boolean add(E e)
    {
        return map.put(e, PRESENT) == null;
    }

    @Override
    public final boolean remove(Object o)
    {
        return map.remove(o) != null;
    }

    @Override
    public final void clear()
    {
        map.clear();
    }

    @Override
    public final Iterator<E> iterator()
    {
        return map.keySet().iterator();
    }
}
